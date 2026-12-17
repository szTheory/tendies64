#!/usr/bin/env python3
"""Out-of-tree mutant driver for the Phase 10 VG, VID and CORE tests (plan 10-01).

Modeled on scripts/k5-mutants.py. Each mutant is a small text edit of tracked
production source. The edit is never applied in the working tree: --run creates
a throwaway git worktree under build/10-mutants, applies the edits there,
builds the core library with the gate flags (Werror on) and links the named
test binaries. A mutant is

  KILLED    it compiled, the accepted baseline passed in the same worktree, and a
            named check failed with a failed CHECK line of its own test file
            (OWN_CHECK_LINE) or, for a matrix check, the expected COMPARATOR
            label;
  SURVIVED  it compiled and every named check passed;
  INVALID   the build failed (a mutant that does not compile is never a kill).

Two controls prove the driver itself: an equivalent edit that must SURVIVE and
an edit that cannot compile and must be INVALID. A green process therefore
never stands for a reached comparator. Plan 10-01 ships the controls only; the
plans 10-02 (K1), 10-06 and 10-07 (VG) and 10-10 and 10-12 (VID and CORE) append
mutant rows to MUTANTS and the test sources they need to TEST_SOURCES.

The controls use the existing core/tests/test_rdp_depth.c read-only: the source
is compiled in the worktree and never edited (it is bound by the oracle
authority record).

Modes:
  --list                     one line per mutant or control
  --check-anchors            every edit anchor occurs exactly once in its tracked
                             file and differs from its replacement
  --run [ID ...]             build and classify (default: all mutants and both
                             controls); --no-controls skips the controls

Exit codes: 0 all as expected, 1 a survivor or an unexpected control result,
2 usage or a dirty tree (tracked files outside .planning/ must equal the
committed source; planning records cannot affect a mutant), 3 an anchor missing
or not unique, 4 a baseline failure. Standard library only; run with
`python3 -B`. No absolute path is printed. Results go to RESULTS.
"""

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORKTREE = "build/10-mutants/wt"
RESULTS = "build/gate/10-p10-results.txt"
ASSET = "build/fixtures/ipl3_compat.z64"
ASSET_PIN_SOURCE = "scripts/build-boot-fixtures.sh"
FILL_ROM = "build/fixtures/rdp-fill.z64"
FILL_MANIFEST = "fixtures/manifest.json"
FILL_MANIFEST_ID = "rdp-fill"
# plan 14-05 (VER-07): the queue tracer and mixer accepted ROMs of the main tree (build-only manifest
# rows), each checked against the SHA-256 of its manifest row before the worktree test uses it
VER07_ROMS = {
    "T64_QTRACE_ROM": ("build/fixtures/phase13-qtrace-s32k.z64", "qtrace-rom"),
    "T64_QMIX_ROM": ("build/fixtures/phase14-qmix-s32k.z64", "qmix-rom"),
}

# The gate warning flags of core/CMakeLists.txt t64_target_warnings, used to
# compile the test sources next to the core library built by CMake.
WARNING_FLAGS = (
    "-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wstrict-prototypes "
    "-Wmissing-prototypes -Wundef -Wvla -Wcast-qual -Wformat=2 "
    "-Wwrite-strings -Werror"
)
COMPILE_FLAGS = ["-O3", "-DNDEBUG", "-std=c17"] + WARNING_FLAGS.split()
INCLUDES = ["-I", "core", "-I", "core/include", "-I", "tools/common", "-I", "tests"]

# Test binaries the checks run: name -> source. Each links the core library and
# the SHA-256 library built in the worktree. Later plans append their new test
# sources here.
TEST_SOURCES = {
    "test_rdp_depth": "core/tests/test_rdp_depth.c",
    "test_k1_refusal": "core/tests/test_k1_refusal.c",
    "test_vg_gaps": "core/tests/test_vg_gaps.c",
    # plan 13-03 (CARRY-01): specification-derived kills of the perspective copies
    "test_carry_pins": "core/tests/test_carry_pins.c",
    "test_rdp_depth_composite": "core/tests/test_rdp_depth_composite.c",
    "test_digest_v26": "core/tests/test_digest_v26.c",
    "test_state_export_v26": "core/tests/test_state_export_v26.c",
    # plan 13-10: the state 27 digest and state tests (the digest test includes
    # the v26 test source from the same directory)
    "test_digest_v27": "core/tests/test_digest_v27.c",
    "test_state_v27": "core/tests/test_state_v27.c",
    # plan 14-01 (AUD-05): the AI start-interrupt cases
    "test_ai_start_interrupt": "core/tests/test_ai_start_interrupt.c",
    # plan 14-05 (VER-07): split, export and import with the microcode running
    "test_state_v27_microcode": "core/tests/test_state_v27_microcode.c",
    # plan 15-01 (VID-08): the DPC latch cases of the v1.3 family
    "test_dpc_family": "core/tests/test_dpc_family.c",
    # plan 15-02 (VID-09): the detached colour image, NoOp and SyncFull interrupt cases
    "test_rdp_family_images": "core/tests/test_rdp_family_images.c",
    # plan 15-06 (VID-10): the destination element bits and LDV element 4 cases
    "test_rsp_family_decode": "core/tests/test_rsp_family_decode.c",
    # plan 15-07 (VID-10): the VSAR raw slice and 48-bit accumulator rule cases
    "test_rsp_family_acc": "core/tests/test_rsp_family_acc.c",
    # plan 15-13 (VID-10): the family triangle edge rule cases
    "test_rdp_family_triangle": "core/tests/test_rdp_family_triangle.c",
    # plan 10-12: the v26 importer test links the fuzz campaign of the Phase 9
    # import test, so its entry is a list: the test source first, then the others
    "test_state_import_v26": [
        "core/tests/test_state_import_v26.c",
        "core/tests/fuzz_state_import.c",
    ],
}


def source_list(value):
    """The sources of one test binary (a string or a list of strings)."""
    return [value] if isinstance(value, str) else list(value)


def object_name(name, source, index):
    """The object file name of one source of a test binary."""
    return name + ".o" if index == 0 else "%s-%s.o" % (
        name, os.path.splitext(os.path.basename(source))[0])

OWN_CHECK_LINE = re.compile(r"test_[a-z_0-9]+\.c:\d+: CHECK(_INT|_STR)? failed")


def own_check(binary, args):
    """A check of a non-matrix test: killed by a failed CHECK line of its own file."""
    return {"bin": binary, "args": list(args), "labels": None}


def matrix_check(binary, args, labels):
    """A check of a matrix test: killed by one of the COMPARATOR labels."""
    return {"bin": binary, "args": list(args), "labels": labels}


# The v4 perspective division of core/t64_rdp_tmem.c (t64_rdp_tmem_triangle_pixel)
# is textually repeated in t64_rdp_tmem_triangle_pixel_rgba8; the first
# function's header lines make an anchor unique, so the lane anchors below start
# there and run to the correction they remove.
TMEM_V4_PERSPECTIVE_HEAD = (
    "      tile_index >= T64_RDP_TILE_COUNT ||\n"
    "      !t64_rdp_tmem_validate_triangle(machine, tile_index)) return false;\n"
    "  /* Reference 32-bit two's-complement wrap, as in the RGBA8 sampler. */\n"
    "  s = (int64_t)(int32_t)(uint32_t)((uint64_t)s_q16 & UINT64_C(0xffffffff));\n"
    "  t = (int64_t)(int32_t)(uint32_t)((uint64_t)t_q16 & UINT64_C(0xffffffff));\n"
    "  w_q16 = (int64_t)(int32_t)(uint32_t)((uint64_t)w_q16 & UINT64_C(0xffffffff));\n"
    "  if (perspective) {\n"
    "    int64_t s_numerator, t_numerator;\n"
    "    int64_t s_quotient, t_quotient;\n"
    "    int64_t s_remainder, t_remainder;\n"
    "    if (w_q16 == 0) {\n"
    "      /* The reference divide's over/under path: a zero W yields the extreme\n"
    "       * coordinate, which the tile's clamp/mask then maps. */\n"
    "      s = s >= 0 ? INT32_MAX : INT32_MIN;\n"
    "      t = t >= 0 ? INT32_MAX : INT32_MIN;\n"
    "    } else {\n"
    "      s_numerator = s * INT64_C(65536);\n"
    "      t_numerator = t * INT64_C(65536);\n"
    "      s_quotient = s_numerator / w_q16;\n"
    "      t_quotient = t_numerator / w_q16;\n"
    "      s_remainder = s_numerator % w_q16;\n"
    "      t_remainder = t_numerator % w_q16;\n"
)
TMEM_V4_S_FLOOR = (
    "      if (s_remainder != 0 && ((s_numerator < 0) != (w_q16 < 0)))\n"
    "        s_quotient--;\n"
)
TMEM_V4_T_FLOOR = (
    "      if (t_remainder != 0 && ((t_numerator < 0) != (w_q16 < 0)))\n"
    "        t_quotient--;\n"
)

# Plan 13-03 (CARRY-01) anchors. The rgba8 copy of the perspective division starts
# at its own head line (the combiner-profile test, which the v4 copy lacks), then
# repeats the lines of the v4 head after its first line; the floor lines alone are
# not unique, so each rgba8 anchor runs from that head line to the correction.
TMEM_RGBA8_PERSPECTIVE_HEAD = (
    "      !t64_has_rdp_combiner_profile(machine) ||\n"
    "      !t64_rdp_tmem_validate_triangle(machine, tile_index)) return false;\n"
    "  /* The reference interpolators (angrylion-rdp-plus, parallel-rdp) keep S/T/W\n"
    "   * in 32-bit two's-complement and wrap on overflow; the documentation is\n"
    "   * silent, so this is a recorded reference-behavior choice. */\n"
    "  s = (int64_t)(int32_t)(uint32_t)((uint64_t)s_q16 & UINT64_C(0xffffffff));\n"
    "  t = (int64_t)(int32_t)(uint32_t)((uint64_t)t_q16 & UINT64_C(0xffffffff));\n"
    "  w_q16 = (int64_t)(int32_t)(uint32_t)((uint64_t)w_q16 & UINT64_C(0xffffffff));\n"
    "  if (perspective) {\n"
    "    int64_t s_numerator, t_numerator;\n"
    "    int64_t s_quotient, t_quotient;\n"
    "    int64_t s_remainder, t_remainder;\n"
    "    if (w_q16 == 0) {\n"
    "      /* The reference divide's over/under path: a zero W yields the extreme\n"
    "       * coordinate, which the tile's clamp/mask then maps. */\n"
    "      s = s >= 0 ? INT32_MAX : INT32_MIN;\n"
    "      t = t >= 0 ? INT32_MAX : INT32_MIN;\n"
    "    } else {\n"
    "      s_numerator = s * INT64_C(65536);\n"
    "      t_numerator = t * INT64_C(65536);\n"
    "      s_quotient = s_numerator / w_q16;\n"
    "      t_quotient = t_numerator / w_q16;\n"
    "      s_remainder = s_numerator % w_q16;\n"
    "      t_remainder = t_numerator % w_q16;\n"
)
RASTER_PROJECT_S_FLOOR = (
    "    if (s_remainder != 0 && ((s_numerator < 0) != (w < 0))) s_quotient--;\n"
)
RASTER_PROJECT_T_FLOOR = (
    "    if (t_remainder != 0 && ((t_numerator < 0) != (w < 0))) t_quotient--;\n"
)
# from_major also occurs in shade_channel; the dy line that precedes it in
# texture_channel_q16 (words[offset + 5u]) makes the anchor unique.
RASTER_TEXTURE_FROM_MAJOR = (
    "  int64_t dy = pair_q16(words[offset + 5u], words[offset + 7u], shift);\n"
    "  int64_t from_major = floor_div_i64(dx * (x16 - major_x16),\n"
    "                                     INT64_C(65536));\n"
)
DIGEST_VIDEO_PAYLOAD = (
    "          digest_bytes(sink,\n"
    "                       machine->video_packets +\n"
    "                       slot * T64_VIDEO_MAX_PACKET_BYTES,\n"
    "                       length);\n"
)

# One table. Anchors are the shortest unique multi-line strings of the committed
# source; the anchor check keeps a refactor from silently retiring a mutant.
MUTANTS = [
    {
        "id": "state27-active-end-omit-digest",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the dpc_active_end hash call removed from the state 27 stream of t64_digest_stream (plan 13-10; the completeness case sees the member leave the stream)",
        "edits": [
            (
                "core/t64_digest.c",
                "          hash_u32_new27(sink, rdp->dpc_active_end);\n",
                "          (void)rdp->dpc_active_end;\n",
            )
        ],
        "kill": [own_check("test_digest_v27", ["--case", "v27-completeness"])],
        "record": [],
    },
    {
        "id": "state27-pipe-open-omit-digest",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the dpc_pipe_open hash call removed from the state 27 stream of t64_digest_stream (plan 13-10; the completeness case sees the member leave the stream)",
        "edits": [
            (
                "core/t64_digest.c",
                "          hash_u32_new27(sink, rdp->dpc_pipe_open ? 1u : 0u);\n",
                "          (void)rdp->dpc_pipe_open;\n",
            )
        ],
        "kill": [own_check("test_digest_v27", ["--case", "v27-completeness"])],
        "record": [],
    },
    {
        "id": "state27-active-end-omit-export",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the exported dpc_active_end word carries dpc_end instead (the digest walker is the export walker, so the true latch never reaches the blob; plan 13-10, the round trip sees the imported member differ from the injected one)",
        "edits": [
            (
                "core/t64_digest.c",
                "          hash_u32_new27(sink, rdp->dpc_active_end);\n",
                "          hash_u32_new27(sink, rdp->dpc_end);\n",
            )
        ],
        "kill": [own_check("test_state_v27", ["--case", "v27-roundtrip"])],
        "record": [],
    },
    {
        "id": "state27-pipe-open-omit-export",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the exported dpc_pipe_open word carries dpc_flush instead (plan 13-10, the round trip sees the imported flag differ from the injected one)",
        "edits": [
            (
                "core/t64_digest.c",
                "          hash_u32_new27(sink, rdp->dpc_pipe_open ? 1u : 0u);\n",
                "          hash_u32_new27(sink, rdp->dpc_flush ? 1u : 0u);\n",
            )
        ],
        "kill": [own_check("test_state_v27", ["--case", "v27-roundtrip"])],
        "record": [],
    },
    {
        "id": "state27-active-end-omit-import",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the state 27 reader consumes dpc_active_end but never stores it, so the commit leaves it zero (plan 13-10; the round trip sees the member and the digest differ)",
        "edits": [
            (
                "core/t64_state.c",
                "      STATE_STORE(r, rdp->dpc_active_end, active_end);\n",
                "      (void)active_end;\n",
            )
        ],
        "kill": [own_check("test_state_v27", ["--case", "v27-roundtrip"])],
        "record": [],
    },
    {
        "id": "state27-pipe-open-omit-import",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the state 27 reader consumes dpc_pipe_open but never stores it (plan 13-10; the round trip sees the flag and the digest differ)",
        "edits": [
            (
                "core/t64_state.c",
                "      FBOOL(rdp->dpc_pipe_open);\n",
                "      (void)state_rd_bool(r);\n",
            )
        ],
        "kill": [own_check("test_state_v27", ["--case", "v27-roundtrip"])],
        "record": [],
    },
    {
        "id": "control-equivalent-depth-cap",
        "tag": "control",
        "expect": "SURVIVED",
        "title": "primitive Z cap written as >= 0x8000 instead of > 0x7fff (equivalent for an unsigned integer)",
        "edits": [
            (
                "core/t64_rdp_depth.c",
                "    if (raw_z > UINT32_C(0x7fff)) raw_z = UINT32_C(0x7fff);\n",
                "    if (raw_z >= UINT32_C(0x8000)) raw_z = UINT32_C(0x7fff);\n",
            )
        ],
        "kill": [],
        "record": [],
        # The whole existing depth test binary (every case) must still pass.
        "all_pass": [own_check("test_rdp_depth", [])],
    },
    {
        "id": "k1-predicate-widened",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "depth predicate widened to descriptors 11 and 12 (shipped Z refusal must be pinned by K1)",
        "edits": [
            (
                "core/t64_internal.h",
                "static inline bool t64_has_rdp_depth_profile(const t64_machine *machine) {\n"
                "  return (machine != NULL && machine->profile.descriptor_version == 10u &&\n",
                "static inline bool t64_has_rdp_depth_profile(const t64_machine *machine) {\n"
                "  return (machine != NULL &&\n"
                "          (machine->profile.descriptor_version == 10u ||\n"
                "           machine->profile.descriptor_version == 11u ||\n"
                "           machine->profile.descriptor_version == 12u) &&\n",
            )
        ],
        "kill": [
            own_check("test_k1_refusal", ["--case", "dispatch-refusal"]),
            own_check("test_k1_refusal", ["--case", "apply-refusal"]),
        ],
        "record": [],
    },
    {
        "id": "vg01-decal-strict",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "decal tolerance comparison <= written as < (equality must pass, VG-01 a)",
        "edits": [
            (
                "core/t64_rdp_depth.c",
                "      passed = difference <= tolerance;\n",
                "      passed = difference < tolerance;\n",
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "decal-equality"])],
        "record": [],
    },
    {
        "id": "vg01-zcap-7ffe",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "primitive Z cap 0x7fff lowered to 0x7ffe in both literals (VG-01 b; the existing test_rdp_depth also kills it, so the named check here is the recorded kill)",
        "edits": [
            (
                "core/t64_rdp_depth.c",
                "    if (raw_z > UINT32_C(0x7fff)) raw_z = UINT32_C(0x7fff);\n",
                "    if (raw_z > UINT32_C(0x7ffe)) raw_z = UINT32_C(0x7ffe);\n",
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "primitive-z-saturation"])],
        "record": [own_check("test_rdp_depth", [])],
    },
    {
        "id": "vg01-delta-floor",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "per-pixel delta ceiling written as a floor, the + UINT64_C(8191) term removed (VG-01 c)",
        "edits": [
            (
                "core/t64_rdp_depth.c",
                "    delta_sum = (delta_sum + UINT64_C(8191)) / UINT64_C(8192);\n",
                "    delta_sum = delta_sum / UINT64_C(8192);\n",
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "delta-ceiling"])],
        "record": [],
    },
    {
        "id": "vg-zexp-decode-top",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "exponent 7 decode add 0x3f800 raised to 0x3f801 (the new decal probes fix every decoded value to the unit; an added row beyond the 10-06 list)",
        "edits": [
            (
                "core/t64_rdp_depth.c",
                "  static const uint32_t add[8] = {\n"
                "      UINT32_C(0x00000), UINT32_C(0x20000), UINT32_C(0x30000),\n"
                "      UINT32_C(0x38000), UINT32_C(0x3c000), UINT32_C(0x3e000),\n"
                "      UINT32_C(0x3f000), UINT32_C(0x3f800)};\n",
                "  static const uint32_t add[8] = {\n"
                "      UINT32_C(0x00000), UINT32_C(0x20000), UINT32_C(0x30000),\n"
                "      UINT32_C(0x38000), UINT32_C(0x3c000), UINT32_C(0x3e000),\n"
                "      UINT32_C(0x3f000), UINT32_C(0x3f801)};\n",
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "z-exponent-boundaries"])],
        "record": [own_check("test_rdp_depth", [])],
    },
    {
        "id": "vg-zexp-compress-round",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "mantissa floored by the table shift written as round-half-up (linear 0x3f must keep mantissa 0; an added row beyond the 10-06 list)",
        "edits": [
            (
                "core/t64_rdp_depth.c",
                "  mantissa = (linear_z - start[exponent]) >> shift[exponent];\n",
                "  mantissa = ((linear_z - start[exponent]) +\n"
                "              ((UINT32_C(1) << shift[exponent]) >> 1)) >>\n"
                "             shift[exponent];\n",
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "z-exponent-boundaries"])],
        "record": [own_check("test_rdp_depth", [])],
    },
    {
        "id": "vi-clock-48600000",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "VI source clock 48,681,812 changed to 48,600,000 in core/t64_vi.c (standard NTSC field vector; core/t64_ai.c is not touched)",
        "edits": [
            (
                "core/t64_vi.c",
                "#define T64_VI_SOURCE_CLOCK UINT64_C(48681812)\n",
                "#define T64_VI_SOURCE_CLOCK UINT64_C(48600000)\n",
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "ntsc-clock"])],
        "record": [],
    },
    {
        "id": "vg03-alpha255-v9",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "v9 read function alpha (bit 0 clear maps to 0) replaced by the constant 255 (VG-03)",
        "edits": [
            (
                "core/t64_vi.c",
                "    sample_out->alpha = (pixel & UINT16_C(1)) != 0u ? 255u : 0u;\n",
                "    sample_out->alpha = 255u;\n",
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "rgba5551-alpha-clear"])],
        "record": [],
    },
    {
        "id": "vg03-alpha255-v8",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "v8 renderer alpha (bit 0 clear maps to 0) replaced by the constant 255 (VG-03)",
        "edits": [
            (
                "core/t64_vi.c",
                "        output[output_index + 3u] =\n"
                "            (pixel & UINT16_C(1)) != 0u ? 255u : 0u;\n",
                "        output[output_index + 3u] = 255u;\n",
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "rgba5551-alpha-clear"])],
        "record": [],
    },
    {
        "id": "vg02-parity-ignored",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "selected parity term (vi->field & 1) removed from the v9 filter row index (VG-02)",
        "edits": [
            (
                "core/t64_vi.c",
                "                                     ? source_y_index * 2u + (vi->field & 1u)\n",
                "                                     ? source_y_index * 2u\n",
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "serrate-filter-parity"])],
        "record": [],
    },
    {
        "id": "vg02-next-row",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "v9 same-parity next row (+2 under serrate) replaced by the next row (+1) (VG-02)",
        "edits": [
            (
                "core/t64_vi.c",
                "      const uint64_t source_y1 = serrate ? source_y0 + 2u : source_y0 + 1u;\n",
                "      const uint64_t source_y1 = source_y0 + 1u;\n",
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "serrate-filter-parity"])],
        "record": [],
    },
    {
        "id": "vg04-floor-off-s",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "perspective division: the negative-remainder floor correction of the S lane removed in the v4 texel path (VG-04)",
        "edits": [
            (
                "core/t64_rdp_tmem.c",
                TMEM_V4_PERSPECTIVE_HEAD + TMEM_V4_S_FLOOR + TMEM_V4_T_FLOOR,
                TMEM_V4_PERSPECTIVE_HEAD + "      (void)s_remainder;\n" + TMEM_V4_T_FLOOR,
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "perspective-floor"])],
        "record": [],
    },
    {
        "id": "vg04-floor-off-t",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "perspective division: the negative-remainder floor correction of the T lane removed in the v4 texel path (VG-04)",
        "edits": [
            (
                "core/t64_rdp_tmem.c",
                TMEM_V4_PERSPECTIVE_HEAD + TMEM_V4_S_FLOOR + TMEM_V4_T_FLOOR,
                TMEM_V4_PERSPECTIVE_HEAD + TMEM_V4_S_FLOOR + "    (void)t_remainder;\n",
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "perspective-floor"])],
        "record": [],
    },
    {
        "id": "vg05-shade-trunc",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "shade_channel: the major-displacement product dx * (x - major) truncates toward zero instead of flooring (VG-05 a; the texture sibling texture_channel_q16 is not touched)",
        "edits": [
            (
                "core/t64_rdp_raster.c",
                "  int64_t dy = pair_q16(words[9], words[11], (unsigned)shift);\n"
                "  int64_t from_major = floor_div_i64(dx * (x16 - major_x16),\n"
                "                                     INT64_C(65536));\n",
                "  int64_t dy = pair_q16(words[9], words[11], (unsigned)shift);\n"
                "  int64_t from_major = (dx * (x16 - major_x16)) / INT64_C(65536);\n",
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "shade-floor-bayer"])],
        "record": [],
    },
    {
        "id": "vg05-bayer-shift2",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "Bayer colour-dither bias shifted right by 2 instead of 1 (VG-05 b)",
        "edits": [
            (
                "core/t64_rdp_raster.c",
                "  case 1u: return (uint8_t)(bayer[y & 3u][x & 3u] >> 1);\n",
                "  case 1u: return (uint8_t)(bayer[y & 3u][x & 3u] >> 2);\n",
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "shade-floor-bayer"])],
        "record": [],
    },
    {
        "id": "v26-sidecar-invalidation-removed",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the hidden depth sidecar entry of a written granule is no longer cleared in t64_rdp_memory_coverage_invalidate (plan 10-10; the descriptor 10 test_rdp_depth also kills it and is recorded)",
        "edits": [
            (
                "core/t64_rdp_pipeline.c",
                "      machine->rdp_depth_hidden[granule] = 0u;\n",
                "      (void)granule;\n",
            )
        ],
        "kill": [own_check("test_rdp_depth_composite", ["--case", "depth-composite-sidecar"])],
        "record": [own_check("test_rdp_depth", [])],
    },
    {
        "id": "v26-digest-omit-scalar",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the primitive_z depth scalar hash call removed from the v26 branch of t64_digest_stream (moved here from plan 10-09)",
        "edits": [
            (
                "core/t64_digest.c",
                "        hash_u32_new(sink, rdp->primitive_z);\n",
                "        (void)rdp->primitive_z;\n",
            )
        ],
        "kill": [own_check("test_digest_v26", ["--case", "v26-completeness"])],
        "record": [],
    },
    {
        "id": "v26-digest-omit-hidden",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the hidden depth table emission removed from the section 8 tail of the v26 stream (moved here from plan 10-09)",
        "edits": [
            (
                "core/t64_digest.c",
                "          digest_bytes_class(sink, machine->rdp_depth_hidden,\n"
                "                             T64_RDP_DEPTH_HIDDEN_BYTES(\n"
                "                             machine->profile.rdram_bytes),\n"
                "                             T64_DIGEST_CLASS_NEW);\n",
                "          (void)machine->rdp_depth_hidden;\n",
            )
        ],
        "kill": [own_check("test_digest_v26", ["--case", "v26-completeness"])],
        "record": [],
    },
    {
        "id": "v26-export-omit-hidden",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the hidden depth table bytes removed from the section 8 tail the state 26 export streams (plan 10-11; export-v26-idle sees the size and the decoder mismatch)",
        "edits": [
            (
                "core/t64_digest.c",
                "          digest_bytes_class(sink, machine->rdp_depth_hidden,\n"
                "                             T64_RDP_DEPTH_HIDDEN_BYTES(\n"
                "                             machine->profile.rdram_bytes),\n"
                "                             T64_DIGEST_CLASS_NEW);\n",
                "          (void)machine->rdp_depth_hidden;\n",
            )
        ],
        "kill": [own_check("test_state_export_v26", ["--case", "export-v26-idle"])],
        "record": [],
    },
    {
        "id": "v26-export-version-word-1",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "state_container_version_for returns the version 1 word for state 26 too (the writer stops marking state 26 with word 2; plan 10-11)",
        "edits": [
            (
                "core/t64_state.c",
                "  return state_version == 26u ? T64_STATE_CONTAINER_VERSION_V2\n"
                "                              : T64_STATE_CONTAINER_VERSION;\n",
                "  (void)state_version;\n"
                "  return T64_STATE_CONTAINER_VERSION;\n",
            )
        ],
        "kill": [own_check("test_state_export_v26", ["--case", "export-v26-idle"])],
        "record": [],
    },
    {
        "id": "v26-reader-pairing-dropped",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the importer's header check no longer pairs the version word with the state word (any word up to 2 passes; plan 10-11, T-10-52)",
        "edits": [
            (
                "core/t64_state.c",
                "  if (state_be32(bytes + HDR_CONTAINER_VERSION) !=\n"
                "      state_container_version_for(state_be32(bytes + HDR_STATE_VERSION))) {\n",
                "  if (state_be32(bytes + HDR_CONTAINER_VERSION) > 2u) {\n",
            )
        ],
        "kill": [own_check("test_state_export_v26", ["--case", "export-v26-idle"])],
        "record": [],
    },
    {
        "id": "v26-import-skip-hidden",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the state 26 reader consumes the hidden depth table but never copies it into the machine, so the commit leaves it zeroed (plan 10-12; import-v26-roundtrip sees the table and the digest differ)",
        "edits": [
            (
                "core/t64_state.c",
                "    entries = state_rd_bytes(r, m->rdp_depth_hidden, hidden_bytes);\n",
                "    entries = state_rd_bytes(r, NULL, hidden_bytes);\n",
            )
        ],
        "kill": [own_check("test_state_import_v26", ["--case", "roundtrip"])],
        "record": [],
    },
    {
        "id": "v26-import-depth-after-proof",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the triangle-render proof gets no depth members, as when the scalars were applied after it (the state 25 reading; plan 10-12, Research Pitfall 3: a Z triangle in flight is refused)",
        "edits": [
            (
                "core/t64_state.c",
                "    triangle.view.depth_address = depth_address;\n"
                "    triangle.view.depth_valid = depth_valid;\n"
                "    triangle.view.primitive_depth_valid = primitive_depth_valid;\n",
                "    triangle.view.depth_address = 0u;\n"
                "    triangle.view.depth_valid = false;\n"
                "    triangle.view.primitive_depth_valid = false;\n",
            )
        ],
        "kill": [own_check("test_state_import_v26", ["--case", "roundtrip"])],
        "record": [],
    },
    {
        "id": "v26-import-addr-unchecked",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the ADDR_RANGE check of the depth image address removed from the state 26 reader (plan 10-12, T-10-26; import-v26-hostile sees the out-of-range and unaligned rows accepted)",
        "edits": [
            (
                "core/t64_state.c",
                "    STATE_CHECK(r, (depth_address & UINT32_C(7)) == 0u &&\n"
                "                       ((uint64_t)depth_address + 2u <=\n"
                "                            (uint64_t)m->profile.rdram_bytes ||\n"
                "                        (t64_has_si_v27_profile(m) &&\n"
                "                         depth_address == T64_RDP_DETACHED_Z_IMAGE_ADDRESS)),\n"
                "                T64_STATE_REASON_FIELD_RANGE, T64_STATE_RULE_ADDR_RANGE);\n",
                "    STATE_CHECK(r, true,\n"
                "                T64_STATE_REASON_FIELD_RANGE, T64_STATE_RULE_ADDR_RANGE);\n",
            )
        ],
        "kill": [own_check("test_state_import_v26", ["--case", "hostile"])],
        "record": [],
    },
    {
        "id": "v26-import-z-products-unchecked",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the Z product proof of the triangle-render proof never runs (the image width test short-circuits it; plan 10-12, T-10-26; import-v26-hostile sees the overflowing packet accepted)",
        "edits": [
            (
                "core/t64_state.c",
                "    STATE_CHECK(r, triangle->view.image_width != 0u &&\n"
                "                       state_z_products_bounded(triangle->packet,\n",
                "    STATE_CHECK(r, triangle->view.image_width != 0u ||\n"
                "                       state_z_products_bounded(triangle->packet,\n",
            )
        ],
        "kill": [own_check("test_state_import_v26", ["--case", "hostile"])],
        "record": [],
    },
    {
        "id": "v26-digest-omit-vi-phase-cycles",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the phase_cycles hash call removed from the VI section of t64_digest_stream (plan 10-20, W2-03: the committed completeness case must see a dropped VI member)",
        "edits": [
            (
                "core/t64_digest.c",
                "      hash_u64(sink, vi->phase_cycles);\n",
                "      (void)vi->phase_cycles;\n",
            )
        ],
        "kill": [own_check("test_digest_v26", ["--case", "v26-completeness"])],
        "record": [],
    },
    {
        "id": "z-limit-half",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the product limit of state_z_products_bounded doubled (INT64_MAX / 2 instead of INT64_MAX / 4, plan 11-22, W2-01: the boundary case must see the importer accept the first packet the live preflight refuses)",
        "edits": [
            (
                "core/t64_state.c",
                "  const uint64_t product_limit = (uint64_t)INT64_MAX / UINT64_C(4);\n",
                "  const uint64_t product_limit = (uint64_t)INT64_MAX / UINT64_C(2);\n",
            )
        ],
        "kill": [own_check("test_state_import_v26", ["--case", "z-product-bound"])],
        "record": [],
    },
    {
        "id": "z-divisor-plus-one",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the dy product test of state_z_products_bounded divides by y_bound + 1 (plan 11-22, W2-01: the boundary case must see the importer refuse the last packet the live preflight accepts)",
        "edits": [
            (
                "core/t64_state.c",
                "           (y_bound != 0u && abs_dy > product_limit / y_bound));\n",
                "           (y_bound != 0u && abs_dy > product_limit / (y_bound + 1u)));\n",
            )
        ],
        "kill": [own_check("test_state_import_v26", ["--case", "z-product-bound"])],
        "record": [],
    },
    {
        "id": "carry-rgba8-s-floor",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "perspective division: the negative-remainder floor correction of the S lane removed in the combiner rgba8 texel path (CARRY-01)",
        "edits": [
            (
                "core/t64_rdp_tmem.c",
                TMEM_RGBA8_PERSPECTIVE_HEAD + TMEM_V4_S_FLOOR + TMEM_V4_T_FLOOR,
                TMEM_RGBA8_PERSPECTIVE_HEAD + "      (void)s_remainder;\n" + TMEM_V4_T_FLOOR,
            )
        ],
        "kill": [own_check("test_carry_pins", ["--case", "perspective-copies"])],
        "record": [],
    },
    {
        "id": "carry-rgba8-t-floor",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "perspective division: the negative-remainder floor correction of the T lane removed in the combiner rgba8 texel path (CARRY-01)",
        "edits": [
            (
                "core/t64_rdp_tmem.c",
                TMEM_RGBA8_PERSPECTIVE_HEAD + TMEM_V4_S_FLOOR + TMEM_V4_T_FLOOR,
                TMEM_RGBA8_PERSPECTIVE_HEAD + TMEM_V4_S_FLOOR + "    (void)t_remainder;\n",
            )
        ],
        "kill": [own_check("test_carry_pins", ["--case", "perspective-copies"])],
        "record": [],
    },
    {
        "id": "carry-proj-s-floor",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "project_texture_q16: the negative-remainder floor correction of the S lane removed in the LOD projection (CARRY-01)",
        "edits": [
            (
                "core/t64_rdp_raster.c",
                RASTER_PROJECT_S_FLOOR,
                "    (void)s_remainder;\n",
            )
        ],
        "kill": [own_check("test_carry_pins", ["--case", "perspective-copies"])],
        "record": [],
    },
    {
        "id": "carry-proj-t-floor",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "project_texture_q16: the negative-remainder floor correction of the T lane removed in the LOD projection (CARRY-01)",
        "edits": [
            (
                "core/t64_rdp_raster.c",
                RASTER_PROJECT_T_FLOOR,
                "    (void)t_remainder;\n",
            )
        ],
        "kill": [own_check("test_carry_pins", ["--case", "perspective-copies"])],
        "record": [],
    },
    {
        "id": "carry-texture-from-major",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "texture_channel_q16: the major-edge displacement product truncates toward zero instead of flooring (CARRY-01; the shade sibling is covered by vg05-shade-trunc)",
        "edits": [
            (
                "core/t64_rdp_raster.c",
                RASTER_TEXTURE_FROM_MAJOR,
                "  int64_t dy = pair_q16(words[offset + 5u], words[offset + 7u], shift);\n"
                "  int64_t from_major = (dx * (x16 - major_x16)) / INT64_C(65536);\n",
            )
        ],
        "kill": [own_check("test_carry_pins", ["--case", "perspective-copies"])],
        "record": [],
    },
    {
        "id": "carry-w5-payload-digest",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "state digest: the retained video packet payload bytes are no longer hashed (W-5; the full gate already fails this mutant, this row adds a specification-derived kill)",
        "edits": [
            (
                "core/t64_digest.c",
                DIGEST_VIDEO_PAYLOAD,
                "          (void)length;\n",
            )
        ],
        "kill": [own_check("test_carry_pins", ["--case", "video-payload"])],
        "record": [],
    },
    {
        "id": "aud05-idle-raise-omit",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the start-interrupt raise removed from submit_dma (plan 14-01, AUD-05; a length write that starts a descriptor from idle no longer sets MI AI pending, the idle-start case sees the bit clear)",
        "edits": [
            (
                "core/t64_ai.c",
                "    if (t64_has_ai_start_interrupt_policy(machine)) {\n"
                "      t64_mi_set_pending(machine, T64_MI_INTERRUPT_AI);\n",
                "    if (t64_has_ai_start_interrupt_policy(machine)) {\n"
                "      (void)machine;\n",
            )
        ],
        "kill": [own_check("test_ai_start_interrupt", ["--case", "idle-start"])],
        "record": [],
    },
    {
        "id": "aud05-queued-submit-raise",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "submit_dma raises MI AI pending on every accepted submission, also when the descriptor is only queued behind an active one (plan 14-01, AUD-05; the queued-behind-active case sees the bit set after the acknowledge)",
        "edits": [
            (
                "core/t64_ai.c",
                "    ai->phase_remainder = remainder;\n"
                "    if (t64_has_ai_start_interrupt_policy(machine)) {\n"
                "      t64_mi_set_pending(machine, T64_MI_INTERRUPT_AI);\n"
                "    }\n"
                "  }\n",
                "    ai->phase_remainder = remainder;\n"
                "  }\n"
                "  if (t64_has_ai_start_interrupt_policy(machine)) {\n"
                "    t64_mi_set_pending(machine, T64_MI_INTERRUPT_AI);\n"
                "  }\n",
            )
        ],
        "kill": [own_check("test_ai_start_interrupt", ["--case", "queued-behind-active"])],
        "record": [],
    },
    {
        "id": "ver07-import-sp-active-omit",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the state importer reads the active SP DMA descriptor and never stores it (plan 14-05, VER-07; the import at an in-flight cut loses class (a), the re-export differs and the run diverges)",
        "edits": [
            (
                "core/t64_state.c",
                "  state_read_sp_descriptor(r, &descriptor);\n"
                "  STATE_STORE(r, m->sp.active, descriptor);\n",
                "  state_read_sp_descriptor(r, &descriptor);\n",
            )
        ],
        "kill": [own_check("test_state_v27_microcode", ["--case", "import-qmix"])],
        "record": [],
    },
    {
        "id": "ver07-export-ai-queued-drop",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the exporter and digest stream stops the AI descriptor loop after one descriptor, dropping the queued one (plan 14-05, VER-07; split stays equal because export and digest share the stream, research C7; the import at a cut with two descriptors queued is killed by the after-import comparison)",
        "edits": [
            (
                "core/t64_digest.c",
                "    hash_u32(sink, ai->sequence_exhausted ? 1u : 0u);\n"
                "    for (logical = 0u; logical < ai->descriptor_count; logical++) {\n",
                "    hash_u32(sink, ai->sequence_exhausted ? 1u : 0u);\n"
                "    for (logical = 0u; logical < ai->descriptor_count && logical < 1u; logical++) {\n",
            )
        ],
        "kill": [own_check("test_state_v27_microcode", ["--case", "import-qmix"])],
        "record": [],
    },
    {
        "id": "control-no-compile",
        "tag": "control",
        "expect": "INVALID",
        "title": "a deliberately non-compiling source (reported INVALID, never KILLED)",
        "edits": [
            (
                "core/t64_rdp_depth.c",
                '#include "t64_internal.h"\n',
                '#include "t64_internal.h"\n#error p10-control: this line must not compile\n',
            )
        ],
        "kill": [],
        "record": [],
    },
    {
        "id": "vid08-pending-start-drop",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the latched START is discarded at drain instead of starting the pending transfer (plan 15-01, VID-08; the start-while-busy case reads CURRENT at the old end after the drain)",
        "edits": [
            (
                "core/t64_internal.h",
                "  if (!t64_has_dpc_latch_policy(machine) ||\n"
                "      rdp->dpc_current < rdp->dpc_active_end || !rdp->dpc_start_valid ||\n"
                "      !rdp->dpc_end_valid) {\n"
                "    return;\n"
                "  }\n"
                "  rdp->dpc_current = rdp->dpc_start;\n"
                "  rdp->dpc_active_end = rdp->dpc_end;\n",
                "  if (!t64_has_dpc_latch_policy(machine) ||\n"
                "      rdp->dpc_current < rdp->dpc_active_end || !rdp->dpc_start_valid ||\n"
                "      !rdp->dpc_end_valid) {\n"
                "    return;\n"
                "  }\n",
            )
        ],
        "kill": [own_check("test_dpc_family", ["--case", "start-while-busy"])],
        "record": [],
    },
    {
        "id": "vid08-end-after-drain-ignore",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "an END write with no START latched after the drain is accepted but ignored (plan 15-01, VID-08; the incremental-end case reads the old END and fetches nothing)",
        "edits": [
            (
                "core/t64_rdp.c",
                "    if (t64_has_dpc_latch_policy(machine)) {\n"
                "      /* docs/spec/dpc-pending-cases.md: a latched START starts at this END\n",
                "    if (t64_has_dpc_latch_policy(machine)) {\n"
                "      if (!rdp->dpc_start_valid && rdp->dpc_current >= rdp->dpc_active_end)\n"
                "        return T64_STATUS_OK;\n"
                "      /* docs/spec/dpc-pending-cases.md: a latched START starts at this END\n",
            )
        ],
        "kill": [own_check("test_dpc_family", ["--case", "incremental-end"])],
        "record": [],
    },
    {
        "id": "vid08-busy-clears-at-drain",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "status bits 5 and 6 clear when the words drain instead of when the SyncFull completes (plan 15-01, VID-08; the busy-until-syncfull case reads STATUS 0x080 at the drain)",
        "edits": [
            (
                "core/t64_rdp.c",
                "  if (t64_has_dpc_latch_policy(machine) && rdp->dpc_pipe_open)\n",
                "  if (t64_has_dpc_latch_policy(machine) && rdp->dpc_pipe_open && rdp->busy)\n",
            )
        ],
        "kill": [own_check("test_dpc_family", ["--case", "busy-until-syncfull"])],
        "record": [],
    },
    {
        "id": "vid09-noop-refused",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the family NoOp acceptance is removed, so opcode field 0 is refused as an unsupported opcode (plan 15-02, VID-09; the noop case reads refusal 3 and CURRENT stalled at the first NoOp)",
        "edits": [
            (
                "core/t64_internal.h",
                "static inline bool t64_has_rdp_noop_policy(const t64_machine *machine) {\n"
                "  return t64_has_si_v3_refinement_profile(machine);\n",
                "static inline bool t64_has_rdp_noop_policy(const t64_machine *machine) {\n"
                "  return false;\n",
            )
        ],
        "kill": [own_check("test_rdp_family_images", ["--case", "noop"])],
        "record": [],
    },
    {
        "id": "vid09-detached-colour-legacy",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the detached image predicate is bypassed, so an earlier id accepts the detached colour image (plan 15-02, VID-09; the legacy-refusals case reads no refusal for D1 on si-v2-s32k)",
        "edits": [
            (
                "core/t64_internal.h",
                "  return t64_has_rdp_detached_image_policy(machine) && format == 4u &&\n",
                "  return machine != NULL && format == 4u &&\n",
            )
        ],
        "kill": [own_check("test_rdp_family_images", ["--case", "legacy-refusals"])],
        "record": [],
    },
    {
        "id": "vid10-dest-high-refused",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the family acceptance of destination fields 8 to 15 is removed at the divider site, so VRCP, VRCPL and VRCPH with a high destination field refuse (plan 15-06, VID-10; the dest-bits case reads a refusal at W1 of row B2)",
        "edits": [
            (
                "core/t64_rsp.c",
                "         destination_element <= 15u && function <= UINT32_C(0x36)))) {\n",
                "         destination_element <= 7u && function <= UINT32_C(0x32)))) {\n",
            )
        ],
        "kill": [own_check("test_rsp_family_decode", ["--case", "dest-bits"])],
        "record": [],
    },
    {
        "id": "vid10-ldv-element4-legacy",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the LDV element predicate is bypassed, so an earlier id accepts LDV element 4 (plan 15-06, VID-10; the decode-legacy case reads no refusal for row L1c on si-v2-s32k)",
        "edits": [
            (
                "core/t64_rsp.c",
                "        !(load && element == 4u && t64_has_rsp_ldv_element_policy(machine))) {\n",
                "        !(load && element == 4u && machine != NULL)) {\n",
            )
        ],
        "kill": [own_check("test_rsp_family_decode", ["--case", "decode-legacy"])],
        "record": [],
    },
    {
        "id": "vid10-vsar-raw-writes-acc",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "a family VSAR raw read also writes VS into the slice it reads, as raw 0 to 2 do (plan 15-07, VID-10; the vsar-raw-slices case reads a changed accumulator after row V1)",
        "edits": [
            (
                "core/t64_rsp.c",
                "      slice_read_only = true;\n",
                "      slice_read_only = false;\n",
            )
        ],
        "kill": [own_check("test_rsp_family_acc", ["--case", "vsar-raw-slices"])],
        "record": [],
    },
    {
        "id": "vid10-acc48-high-preserved",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the family multiply rule keeps ACC47..32 and wraps in 32 bits as the earlier ids do (plan 15-07, VID-10; the acc48-multiply case reads the stale high slice at row M1)",
        "edits": [
            (
                "core/t64_rsp.c",
                "      next_accumulator = (uint64_t)term & RSP_ACCUMULATOR_MASK;\n",
                "      next_accumulator = (accumulator & UINT64_C(0xffff00000000)) |\n"
                "                         ((uint64_t)term & UINT64_C(0xffffffff));\n",
            )
        ],
        "kill": [own_check("test_rsp_family_acc", ["--case", "acc48-multiply"])],
        "record": [],
    },
    {
        "id": "vid10-raster-lft-legacy",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the family span loop reads lft as the earlier ids do, lft 0 making the major edge the left end (plan 15-13, VID-10; the triangle-edges case reads no pixel in row 0 of packet R)",
        "edits": [
            (
                "core/t64_rdp_raster.c",
                "  major_left_flag = family_edges ? UINT64_C(1) : UINT64_C(0);\n",
                "  major_left_flag = UINT64_C(0);\n",
            )
        ],
        "kill": [own_check("test_rdp_family_triangle", ["--case", "triangle-edges"])],
        "record": [],
    },
    {
        "id": "vid10-raster-minor-origin",
        "tag": "mutant",
        "expect": "KILLED",
        "title": "the family minor edges start from XH above YM and from XM below YM again (plan 15-13, VID-10; the triangle-edges case reads row 0 of packet X and rows 4 to 7 of packet R)",
        "edits": [
            (
                "core/t64_rdp_raster.c",
                "  upper_minor_origin = family_edges ? xm16 : xh16;\n",
                "  upper_minor_origin = xh16;\n",
            ),
            (
                "core/t64_rdp_raster.c",
                "  lower_minor_origin = family_edges ? xl16 : xm16;\n",
                "  lower_minor_origin = xm16;\n",
            ),
        ],
        "kill": [own_check("test_rdp_family_triangle", ["--case", "triangle-edges"])],
        "record": [],
    },
]


def log(message):
    print(message, flush=True)


# ---------------------------------------------------------------------------
# anchors


def read_tracked(relative):
    with open(os.path.join(ROOT, relative), "r", encoding="utf-8") as handle:
        return handle.read()


def check_anchors(selected=None):
    """Return a list of problems; empty when every anchor is unique."""
    problems = []
    tracked = subprocess.run(
        ["git", "ls-files"], cwd=ROOT, capture_output=True, text=True, check=False
    )
    tracked_files = set(tracked.stdout.split("\n")) if tracked.returncode == 0 else None
    for name, value in TEST_SOURCES.items():
        for source in source_list(value):
            if tracked_files is not None and source not in tracked_files:
                problems.append("%s: test source not tracked: %s" % (name, source))
    for mutant in MUTANTS:
        if selected is not None and mutant["id"] not in selected:
            continue
        for relative, anchor, replacement in mutant["edits"]:
            if tracked_files is not None and relative not in tracked_files:
                problems.append("%s: file not tracked: %s" % (mutant["id"], relative))
                continue
            try:
                text = read_tracked(relative)
            except OSError:
                problems.append("%s: cannot read %s" % (mutant["id"], relative))
                continue
            count = text.count(anchor)
            if count != 1:
                problems.append(
                    "%s: anchor occurs %d times in %s (want 1)"
                    % (mutant["id"], count, relative)
                )
            if anchor == replacement:
                problems.append("%s: replacement equals anchor in %s" % (mutant["id"], relative))
    # The test sources are compiled by this driver with the warning flags that
    # t64_target_warnings in the top level CMakeLists.txt gives every target.
    cmake_text = " ".join(read_tracked("CMakeLists.txt").split())
    if WARNING_FLAGS.replace(" -Werror", "") not in cmake_text:
        problems.append("warning flags differ from CMakeLists.txt t64_target_warnings")
    return problems


# ---------------------------------------------------------------------------
# process helpers


def run(command, cwd, env=None, timeout=900):
    merged = dict(os.environ)
    if env:
        merged.update(env)
    started = time.time()
    done = subprocess.run(
        command,
        cwd=cwd,
        env=merged,
        capture_output=True,
        text=True,
        timeout=timeout,
        check=False,
    )
    return done, time.time() - started


def tail(done, lines=6):
    """The last lines of a failed command, with the checkout path removed."""
    text = (done.stderr or "") + (done.stdout or "")
    kept = [line.replace(ROOT, "<root>") for line in text.strip().split("\n")[-lines:]]
    return "\n".join("  " + line for line in kept)


def worktree_path():
    return os.path.join(ROOT, WORKTREE)


def remove_worktree():
    path = worktree_path()
    subprocess.run(
        ["git", "worktree", "remove", "--force", WORKTREE],
        cwd=ROOT,
        capture_output=True,
        check=False,
    )
    if os.path.isdir(path):
        shutil.rmtree(path, ignore_errors=True)
    subprocess.run(["git", "worktree", "prune"], cwd=ROOT, capture_output=True, check=False)


def tree_is_clean():
    """True when no tracked file outside .planning/ differs from the commit.

    The throwaway worktree is created from HEAD, so a modified tracked source
    file would make the main tree differ from what the mutants are built from.
    Planning records (for example STATE.md written by the executor before its
    metadata commit) cannot affect a mutant and are not counted.
    """
    done = subprocess.run(
        ["git", "status", "--porcelain", "--untracked-files=no", "--",
         ".", ":(exclude).planning"],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=False,
    )
    return done.returncode == 0 and done.stdout.strip() == ""


def sha256_file(path):
    with open(path, "rb") as handle:
        return hashlib.sha256(handle.read()).hexdigest()


def asset_path_and_check():
    """The cleared openIPL3 asset of the main tree, checked against its pin."""
    path = os.path.join(ROOT, ASSET)
    pin_text = read_tracked(ASSET_PIN_SOURCE)
    match = re.search(r"^EXPECTED_ASSET_SHA256=([0-9a-f]{64})$", pin_text, re.M)
    if match is None or not os.path.isfile(path):
        return None
    return path if sha256_file(path) == match.group(1) else None


def fill_rom_path_and_check():
    """The authored fill ROM of the main tree, checked against its manifest row."""
    path = os.path.join(ROOT, FILL_ROM)
    if not os.path.isfile(path):
        return None
    manifest = json.loads(read_tracked(FILL_MANIFEST))
    rows = [e for e in manifest["entries"] if e.get("id") == FILL_MANIFEST_ID]
    if len(rows) != 1:
        return None
    return path if sha256_file(path) == rows[0].get("sha256") else None


def ver07_rom_paths_and_check():
    """The VER-07 ROMs of the main tree by environment name, each checked against its manifest row."""
    manifest = json.loads(read_tracked(FILL_MANIFEST))
    paths = {}
    for name, (relative, manifest_id) in VER07_ROMS.items():
        path = os.path.join(ROOT, relative)
        rows = [e for e in manifest["entries"] if e.get("id") == manifest_id]
        if len(rows) != 1 or not os.path.isfile(path):
            return None
        if sha256_file(path) != rows[0].get("sha256"):
            return None
        paths[name] = path
    return paths


def preset_values_ok():
    presets = json.loads(read_tracked("CMakePresets.json"))
    gate = [p for p in presets["configurePresets"] if p["name"] == "gate"][0]
    cache = gate["cacheVariables"]
    return (
        gate["generator"] == "Ninja"
        and cache.get("CMAKE_BUILD_TYPE") == "Release"
        and cache.get("T64_WERROR") == "ON"
    )


# ---------------------------------------------------------------------------
# worktree build and checks


class Worktree:
    def __init__(self, asset, fill_rom, ver07_roms):
        self.env = {
            "T64_TEST_IPL3_PATH": asset,
            "T64_TEST_RDP_FILL_PATH": fill_rom,
            # plan 14-05: T64_QTRACE_ROM and T64_QMIX_ROM of the main tree (checked pins)
            **ver07_roms,
            # plan 10-11: the container decoders and the private blob directory
            # of test_state_export_v26 (inside the throwaway worktree)
            "T64_STATE_DECODER": os.path.join(
                worktree_path(), "fixtures", "state", "decode_container_v2.py"),
            "T64_STATE_DECODER_V1": os.path.join(
                worktree_path(), "fixtures", "state", "decode_container.py"),
            "T64_PHASE10_EVIDENCE_DIR": os.path.join(
                worktree_path(), "build", "mut", "evidence"),
            # plan 10-12: the independently authored v26 hostile rows
            "T64_STATE_MUTANT_INVENTORY_V26": os.path.join(
                worktree_path(), "docs", "spec", "state-mutants-v26.txt"),
        }
        self.objects = os.path.join(worktree_path(), "build", "mut")
        self.last_build = None

    def build_core(self):
        done, seconds = run(
            ["cmake", "--build", "--preset", "gate", "--target", "t64_core", "t64_sha256",
             "--parallel", "4"],
            worktree_path(),
        )
        self.last_build = done
        return done.returncode == 0, seconds

    def compile_tests(self):
        os.makedirs(self.objects, exist_ok=True)
        total = 0.0
        for name, value in TEST_SOURCES.items():
            for index, source in enumerate(source_list(value)):
                done, seconds = run(
                    ["cc"] + COMPILE_FLAGS + INCLUDES
                    + ["-c", "-o",
                       os.path.join("build", "mut", object_name(name, source, index)),
                       source],
                    worktree_path(),
                )
                total += seconds
                if done.returncode != 0:
                    return False, total
        return True, total

    def link_tests(self):
        for name, value in TEST_SOURCES.items():
            objects = [
                os.path.join("build", "mut", object_name(name, source, index))
                for index, source in enumerate(source_list(value))
            ]
            done, _ = run(
                ["cc", "-o", os.path.join("build", "mut", name)] + objects
                + [os.path.join("build", "gate", "core", "libt64_core.a"),
                 os.path.join("build", "gate", "tools", "common", "libt64_sha256.a")],
                worktree_path(),
            )
            if done.returncode != 0:
                return False
        return True

    def run_check(self, check):
        done, _ = run(
            [os.path.join("build", "mut", check["bin"])] + check["args"],
            worktree_path(),
            env=self.env,
            timeout=300,
        )
        return done.returncode, done.stderr

    def revert(self):
        run(["git", "checkout", "--", "."], worktree_path())
        done, _ = run(["git", "status", "--porcelain", "--untracked-files=no"], worktree_path())
        return done.stdout.strip() == ""

    def apply_edits(self, edits):
        for relative, anchor, replacement in edits:
            path = os.path.join(worktree_path(), relative)
            with open(path, "r", encoding="utf-8") as handle:
                text = handle.read()
            if text.count(anchor) != 1:
                return False
            with open(path, "w", encoding="utf-8") as handle:
                handle.write(text.replace(anchor, replacement))
        return True


def label_present(stderr, labels):
    return any(("COMPARATOR %s " % label) in stderr for label in labels)


def check_key(check):
    return "%s:%s" % (check["bin"], check["args"][-1] if check["args"] else "all")


def classify(tree, mutant):
    """Return (class, failing check or '-', seconds)."""
    started = time.time()
    if not tree.apply_edits(mutant["edits"]):
        return "ANCHOR", "-", time.time() - started
    built, _ = tree.build_core()
    if not built or not tree.link_tests():
        tree.revert()
        return "INVALID", "-", time.time() - started
    failing = "-"
    result = "SURVIVED"
    for check in mutant["kill"]:
        code, stderr = tree.run_check(check)
        if code == 0:
            continue
        if check["labels"] is not None:
            if label_present(stderr, check["labels"]):
                result, failing = "KILLED", check_key(check)
        elif OWN_CHECK_LINE.search(stderr):
            result, failing = "KILLED", check_key(check)
    for check in mutant.get("all_pass", []):
        code, _ = tree.run_check(check)
        if code != 0:
            result = "KILLED"
            failing = check_key(check)
            break
    for check in mutant["record"]:
        code, _ = tree.run_check(check)
        log("record %s %s exit %d" % (mutant["id"], check["bin"], code))
    clean = tree.revert()
    if not clean:
        return "DIRTY", "-", time.time() - started
    return result, failing, time.time() - started


def run_mode(selected, with_controls):
    if not tree_is_clean():
        log("error: tracked files outside .planning/ are modified; the worktree must equal the committed source")
        return 2
    problems = check_anchors()
    if problems:
        for problem in problems:
            log("anchor: " + problem)
        return 3
    if not preset_values_ok():
        log("error: gate preset is not Ninja, Release and T64_WERROR=ON")
        return 4
    asset = asset_path_and_check()
    if asset is None:
        log("error: the cleared asset is missing or differs from its pin")
        return 4
    fill_rom = fill_rom_path_and_check()
    if fill_rom is None:
        log("error: the authored fill ROM is missing or differs from its manifest row")
        return 4
    ver07_roms = ver07_rom_paths_and_check()
    if ver07_roms is None:
        log("error: a VER-07 ROM is missing or differs from its manifest row")
        return 4
    chosen = [
        m for m in MUTANTS
        if (selected is None or m["id"] in selected)
        and (with_controls or m["tag"] != "control")
    ]
    remove_worktree()
    os.makedirs(os.path.dirname(worktree_path()), exist_ok=True)
    done, _ = run(["git", "worktree", "add", "--detach", WORKTREE, "HEAD"], ROOT)
    if done.returncode != 0:
        log("error: cannot create the worktree")
        return 4
    rows = []
    try:
        tree = Worktree(asset, fill_rom, ver07_roms)
        log("step fixtures 0.0 (the main tree assets are reused; their SHA-256 equals the pins)")
        done, seconds = run(["cmake", "--preset", "gate"], worktree_path())
        log("step configure %.1f" % seconds)
        if done.returncode != 0:
            return 4
        built, seconds = tree.build_core()
        log("step core-build %.1f" % seconds)
        if not built:
            log(tail(tree.last_build))
            return 4
        compiled, seconds = tree.compile_tests()
        log("step test-compile %.1f" % seconds)
        if not compiled or not tree.link_tests():
            return 4
        # The accepted baseline: every named check passes unmutated.
        baseline_started = time.time()
        seen = set()
        for mutant in chosen:
            for check in mutant["kill"] + mutant["record"] + mutant.get("all_pass", []):
                key = (check["bin"], tuple(check["args"]))
                if key in seen:
                    continue
                seen.add(key)
                code, _ = tree.run_check(check)
                if code != 0:
                    log("baseline failure: %s %s" % (check["bin"], " ".join(check["args"])))
                    return 4
        log("step baseline %.1f (%d checks)" % (time.time() - baseline_started, len(seen)))
        for mutant in chosen:
            result, failing, seconds = classify(tree, mutant)
            if result in ("ANCHOR", "DIRTY"):
                log("error: %s: %s" % (mutant["id"], result.lower()))
                return 3 if result == "ANCHOR" else 4
            rows.append((mutant, result, failing, seconds))
            log("mutant %s %s %.1f" % (mutant["id"], result, seconds))
    finally:
        remove_worktree()
    lines = [
        "%s %s %s %.1f %s" % (m["id"], result, m["expect"], seconds, failing)
        for m, result, failing, seconds in rows
    ]
    os.makedirs(os.path.join(ROOT, os.path.dirname(RESULTS)), exist_ok=True)
    with open(os.path.join(ROOT, RESULTS), "w", encoding="utf-8") as handle:
        handle.write("\n".join(lines) + "\n")
    for line in lines:
        log(line)
    return 0 if all(result == m["expect"] for m, result, _, _ in rows) else 1


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawTextHelpFormatter)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--list", action="store_true")
    mode.add_argument("--check-anchors", action="store_true")
    mode.add_argument("--run", nargs="*", metavar="ID")
    parser.add_argument("--no-controls", action="store_true")
    try:
        args = parser.parse_args(argv)
    except SystemExit as error:
        return 2 if error.code not in (0, None) else 0
    if args.list:
        for mutant in MUTANTS:
            print("%s %s %s" % (mutant["id"], mutant["expect"], mutant["title"]))
        return 0
    if args.check_anchors:
        problems = check_anchors()
        for problem in problems:
            print(problem)
        return 3 if problems else 0
    ids = {m["id"] for m in MUTANTS}
    selected = set(args.run) if args.run else None
    if selected is not None and not selected <= ids:
        print("unknown mutant id")
        return 2
    return run_mode(selected, not args.no_controls)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
