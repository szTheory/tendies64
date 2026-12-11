#!/usr/bin/env python3
"""Exercise the RSP no-HLE source, build, mutation, and fetched controls."""

from __future__ import annotations

import collections
import importlib.util
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile


ROOT = pathlib.Path(__file__).resolve().parents[2]
CHECKER_PATH = ROOT / "scripts" / "check-rsp-no-hle.py"
BUILD = pathlib.Path(
    os.environ.get("T64_RSP_NO_HLE_BUILD_DIR", str(ROOT / "build" / "gate"))
).resolve()
SPEC = importlib.util.spec_from_file_location("check_rsp_no_hle", CHECKER_PATH)
if SPEC is None or SPEC.loader is None:
    raise SystemExit("no-HLE checker module could not be loaded")
CHECKER = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(CHECKER)


MUTATION_SEEDS = (
    "host-start-dma-effect",
    "host-sp-write-effect",
    "sp-completion-effect",
    "sp-dma-commit-effect",
    "unreviewed-host-helper",
    "MicroCode_Signature task selector",
    "uCode_CRC case variation",
    "TASK_ID formatted selector",
    "HLE replacement callback",
    "content-digest selection",
    "unnamed DMEM signature early return",
    "hidden production source",
    "hidden RDP/VI source roster entry",
    "t64_core omits RDP/VI source roster",
    "hidden softfloat source",
    "hidden archive object",
    "hidden object file",
    "missing canonical archive object",
    "zero production sources",
    "comments and literals are not dispatch code",
    "anonymous DMEM-dependent decode-helper effect",
    "unreviewed static helper definition",
    "removed static helper definition",
    "anonymous DMEM-dependent SP admission-helper effect",
    "unreviewed SP DMA helper definition",
    "removed SP DMA helper definition",
    "RDP fill production body mutation",
    "triangle raster production body mutation",
    "TMEM load production body mutation",
    "triangle texture sample injected-effect mutation",
    "RDP raw copy-cycle body mutation",
    "missing TMEM object file",
    "missing triangle raster object file",
    "DPC counter bus-window body mutation",
    "DPC profile-gated injected effect",
    "RDP combiner injected effect",
    "RDP blender injected effect",
    "RDP coverage invalidation injected effect",
    "RDP alpha quantizer body mutation",
    "RDP raster coverage route body mutation",
    "CPU scalar coverage invalidation body mutation",
    "CPU masked coverage invalidation body mutation",
    "CPU cache writeback coverage invalidation body mutation",
    "PI coverage invalidation body mutation",
    "SP completion coverage invalidation body mutation",
    "SP RSP DMA coverage invalidation body mutation",
    "VI RGBA8888 scanout body mutation",
    "VI filtered renderer body mutation",
    "VI v8 field timing mutation",
    "AI write-only MMIO body mutation",
    "AI sample producer body mutation",
    "AI scheduler admission body mutation",
    "missing RDP combiner object file",
    "RDP depth evaluate body mutation",
    "RDP apply_pending_command body mutation",
    "RDP set_refusal body mutation",
    "RSP t64_rsp_issue_event resume policy body mutation",
    "SP write_rsp_status resume policy body mutation",
    "SP t64_rsp_validate_status_command resume policy body mutation",
    "SP t64_sp_write_register resume policy body mutation",
    "RSP t64_rsp_issue_event beat policy body mutation",
    "SP t64_sp_rsp_dma_preflight beat policy body mutation",
    "AI submit_dma start interrupt body mutation",
    "AI activate_queued_descriptor start interrupt body mutation",
    "RDP apply_pending_command DPC latch body mutation",
    "RDP command_span_valid DPC latch body mutation",
    "RDP dpc_status_value DPC latch body mutation",
    "RDP finish_if_idle DPC latch body mutation",
    "RDP handle_row DPC latch body mutation",
    "RDP schedule_next_committed DPC latch body mutation",
    "RDP t64_rdp_event DPC latch body mutation",
    "RDP t64_rdp_read_register DPC latch body mutation",
    "RDP t64_rdp_write_register DPC latch body mutation",
    "RDP apply_pending_command detached image body mutation",
    "RDP supported_opcode NoOp body mutation",
    "RSP rsp_decode_divider destination element body mutation",
    "RSP rsp_plan_vector_memory LDV element body mutation",
    "RSP t64_rsp_issue_event VMOV destination element body mutation",
    "RSP rsp_decode_vector_multiply VSAR raw slice and accumulator rule body mutation",
    "RDP t64_rdp_triangle_render_row family edge rule body mutation",
    "missing RDP depth object file",
    "AI audio copy injected-effect mutation",
    "bus decode-region injected-effect mutation",
    "AI device gate revert in t64_audio_info",
    "AI device gate revert in decode_region",
    "SI region bus write injected-effect mutation",
    "SI region decode-region injected-effect mutation",
    "SI region branch removed from decode_region",
    "unreviewed extra core source file",
    "save PI completion injected-effect mutation",
    "save decode-region injected-effect mutation",
    "SRAM region branch removed from decode_region",
    "unreviewed extra core save source file",
    "hidden state source",
    "missing state source",
    "SRAM DMA coverage invalidation call removed",
    "SRAM DMA LL-link invalidation call removed",
    "SI RD64B coverage invalidation call removed",
    "SI RD64B LL-link invalidation call removed",
    "Phase 17 decode_region injected-effect mutation",
    "Phase 17 t64_bus_write injected-effect mutation",
    "Phase 17 t64_bus_write_masked injected-effect mutation",
    "Phase 17 decode_descriptor injected-effect mutation",
    "Phase 17 t64_sp_rsp_dma_preflight injected-effect mutation",
    "Phase 17 t64_sp_rsp_dma_commit injected-effect mutation",
    "Phase 17 t64_sp_complete injected-effect mutation",
    "Phase 17 phase17_zero_read_transfer injected-effect mutation",
    "Phase 17 PIF RAM branch removed from decode_region",
)

# Plan 09-03 pins: the bus bodies edited for the SI region and the two sources
# added with the SI device. Deleting any one of them must fail the guard.
NEW_SI_BODY_PINS = (
    "core/t64_bus.c :: decode_region",
    "core/t64_bus.c :: t64_bus_write",
    "core/t64_bus.c :: t64_bus_write_masked",
)
NEW_SI_SOURCES = ("t64_si.c", "t64_joybus.c")

# Plan 09-04 pins: the PI completion body edited for the SRAM directions (the
# bus bodies re-pinned above carry the SRAM region too) and the save source.
# Deleting any one of them must fail the guard.
# Plan 09-10 (fix FX-01): the two triangle raster bodies added when the bounds
# function was split so the state importer shares the acceptance proof.
# Plan 09-10 (fix L4 WR-02, L1 WR-02 guard part): the two RDRAM writers that
# moved out of the pinned PI body, the SRAM to RDRAM apply of the save device
# and the SI RD64B completion, each invalidate the coverage sidecar and the
# LL link; both bodies are pinned now.
NEW_SAVE_BODY_PINS = (
    "core/t64_pi.c :: t64_pi_complete",
    "core/t64_rdp_raster.c :: t64_rdp_triangle_extent",
    "core/t64_rdp_raster.c :: t64_rdp_triangle_opcode_accepted",
    "core/t64_save.c :: t64_save_sram_dma_apply",
    "core/t64_si.c :: t64_si_complete_event",
)
NEW_SAVE_SOURCES = ("t64_save.c",)

# Plan 09-08: the state container source has no pinned body, only a roster row;
# deleting that row must fail the guard naming the source.
NEW_STATE_SOURCES = ("t64_state.c",)


def require_nonzero_count(count: int, label: str) -> None:
    if count <= 0:
        raise AssertionError(f"{label} count is zero; control suite failed closed")


def _copy_clean_fixture(destination: pathlib.Path) -> tuple[pathlib.Path, pathlib.Path]:
    source_root = destination / "source"
    build_root = destination / "build"
    core = source_root / "core"
    softfloat = core / "softfloat"
    core.mkdir(parents=True)
    softfloat.mkdir(parents=True)
    shutil.copy2(ROOT / "core" / "CMakeLists.txt", core / "CMakeLists.txt")
    shutil.copy2(
        ROOT / "core" / "softfloat" / "sources.cmake", softfloat / "sources.cmake"
    )
    for name in CHECKER.CANONICAL_CORE_SOURCES:
        shutil.copy2(ROOT / "core" / name, core / name)
    softfloat_names, findings = CHECKER._softfloat_sources(ROOT)
    if findings or not softfloat_names:
        raise AssertionError("repository softfloat source inventory is empty or invalid")
    for name in softfloat_names:
        shutil.copy2(ROOT / "core" / "softfloat" / name, softfloat / name)

    build_root.mkdir(parents=True)
    object_destination = build_root / "core" / "CMakeFiles" / "t64_core.dir"
    object_destination.parent.mkdir(parents=True)
    shutil.copytree(
        BUILD / "core" / "CMakeFiles" / "t64_core.dir",
        object_destination,
    )
    shutil.copy2(BUILD / "core" / "libt64_core.a", build_root / "core" / "libt64_core.a")
    ninja = (BUILD / "build.ninja").read_text(encoding="utf-8")
    ninja = ninja.replace(str(ROOT), str(source_root))
    (build_root / "build.ninja").write_text(ninja, encoding="utf-8")
    return source_root, build_root


def _copy_source_only_fixture(destination: pathlib.Path) -> pathlib.Path:
    """Build a minimal source fixture for helper-route controls, without native artifacts."""

    source_root = destination / "source"
    core = source_root / "core"
    softfloat = core / "softfloat"
    softfloat.mkdir(parents=True)
    shutil.copy2(ROOT / "core" / "CMakeLists.txt", core / "CMakeLists.txt")
    shutil.copy2(
        ROOT / "core" / "softfloat" / "sources.cmake", softfloat / "sources.cmake"
    )
    for name in CHECKER.CANONICAL_CORE_SOURCES:
        shutil.copy2(ROOT / "core" / name, core / name)
    softfloat_names, findings = CHECKER._softfloat_sources(ROOT)
    if findings or not softfloat_names:
        raise AssertionError("repository softfloat source inventory is empty or invalid")
    for name in softfloat_names:
        shutil.copy2(ROOT / "core" / "softfloat" / name, softfloat / name)
    return source_root


def _assert_clean(source_root: pathlib.Path, build_root: pathlib.Path) -> None:
    findings, _, scanned = CHECKER.inspect_tree(source_root, build_root)
    require_nonzero_count(scanned, "scanned production source")
    if findings:
        raise AssertionError("clean temporary tree failed: " + " | ".join(findings))


def _must_reject(label: str, source_root: pathlib.Path,
                 build_root: pathlib.Path | None = None) -> None:
    findings, _, scanned = CHECKER.inspect_tree(source_root, build_root)
    require_nonzero_count(scanned, "scanned production source")
    if not findings:
        raise AssertionError(f"mutation accepted: {label}")


def _assert_source_only_clean(source_root: pathlib.Path) -> None:
    findings, _, scanned = CHECKER.inspect_tree(source_root)
    require_nonzero_count(scanned, "scanned production source")
    if findings:
        raise AssertionError(
            "clean source-only fixture failed: " + " | ".join(findings)
        )


def _must_reject_naming(label: str, source_root: pathlib.Path,
                        expected: str) -> None:
    """Like _must_reject, but the guard must also say why (the finding text)."""

    findings, _, scanned = CHECKER.inspect_tree(source_root)
    require_nonzero_count(scanned, "scanned production source")
    if not any(finding == expected for finding in findings):
        raise AssertionError(
            f"mutation not reported as expected: {label}: want {expected!r}, got {findings}"
        )


def _check_si_pin_deletions(source_root: pathlib.Path,
                            build_root: pathlib.Path) -> None:
    """Delete each plan 09-03 pin or source name once: the clean tree is
    accepted first, then the guard must fail with its own message."""

    _assert_clean(source_root, build_root)
    saved_digests = CHECKER.REVIEWED_BODY_DIGESTS
    for label in NEW_SI_BODY_PINS + NEW_SAVE_BODY_PINS:
        if label not in saved_digests:
            raise AssertionError(f"{label} has no reviewed pin to delete")
        CHECKER.REVIEWED_BODY_DIGESTS = {
            key: value for key, value in saved_digests.items() if key != label
        }
        try:
            findings, _, _ = CHECKER.inspect_tree(source_root, build_root)
        finally:
            CHECKER.REVIEWED_BODY_DIGESTS = saved_digests
        expected = f"{label}: reviewed normalized body digest is missing"
        if not any(finding == expected for finding in findings):
            raise AssertionError(f"deleting the pin for {label} was not reported: {findings}")
    saved_sources = CHECKER.CANONICAL_CORE_SOURCES
    for name in NEW_SI_SOURCES + NEW_SAVE_SOURCES + NEW_STATE_SOURCES:
        if name not in saved_sources:
            raise AssertionError(f"{name} is not a reviewed source name")
        CHECKER.CANONICAL_CORE_SOURCES = saved_sources - {name}
        try:
            findings, _, _ = CHECKER.inspect_tree(source_root, build_root)
        finally:
            CHECKER.CANONICAL_CORE_SOURCES = saved_sources
        if not any(
            finding.startswith("core: unreviewed t64_*.c production source(s): ")
            and name in finding
            for finding in findings
        ):
            raise AssertionError(f"deleting the source name {name} was not reported: {findings}")


def _function_definition_span(source: str, name: str) -> tuple[int, int] | None:
    cleaned = CHECKER.strip_c_comments_and_literals(source)
    pattern = r"\b" + re.escape(name) + r"\s*\("
    for match in re.finditer(pattern, cleaned):
        open_paren = cleaned.find("(", match.start())
        paren_depth = 0
        close_paren = None
        for index in range(open_paren, len(cleaned)):
            if cleaned[index] == "(":
                paren_depth += 1
            elif cleaned[index] == ")":
                paren_depth -= 1
                if paren_depth == 0:
                    close_paren = index
                    break
        if close_paren is None:
            continue
        cursor = close_paren + 1
        while cursor < len(cleaned) and cleaned[cursor].isspace():
            cursor += 1
        if cursor >= len(cleaned) or cleaned[cursor] != "{":
            continue
        brace_depth = 0
        for index in range(cursor, len(cleaned)):
            if cleaned[index] == "{":
                brace_depth += 1
            elif cleaned[index] == "}":
                brace_depth -= 1
                if brace_depth == 0:
                    line_start = cleaned.rfind("\n", 0, match.start()) + 1
                    return line_start, index + 1
    return None


def _check_helper_inventory_mutations(temp_root: pathlib.Path) -> int:
    source_root = _copy_source_only_fixture(temp_root / "anonymous-effect")
    findings, _, scanned = CHECKER.inspect_tree(source_root)
    require_nonzero_count(scanned, "scanned production source")
    if findings:
        raise AssertionError("clean source-only fixture failed: " + " | ".join(findings))
    path = source_root / "core" / "t64_rsp.c"
    original = path.read_text(encoding="utf-8")
    anchor = "  return true;\n}\n\nstatic void rsp_commit_vector_effect"
    if anchor not in original:
        raise AssertionError("vector decode helper mutation anchor no longer exists")
    mutation = (
        "  if (machine->sp_dmem[0] == UINT8_C(0x42)) {\n"
        "    effect->values[0] ^= UINT16_C(1);\n"
        "  }\n"
    )
    path.write_text(original.replace(anchor, mutation + anchor, 1), encoding="utf-8")
    _must_reject("anonymous DMEM-dependent decode-helper effect", source_root)

    source_root = _copy_source_only_fixture(temp_root / "added-helper")
    path = source_root / "core" / "t64_rsp.c"
    with path.open("a", encoding="utf-8") as source:
        source.write("\nstatic uint32_t rsp_unreviewed_helper(void) { return 0u; }\n")
    _must_reject("unreviewed static helper definition", source_root)

    source_root = _copy_source_only_fixture(temp_root / "removed-helper")
    path = source_root / "core" / "t64_rsp.c"
    original = path.read_text(encoding="utf-8")
    span = _function_definition_span(original, "rsp_decode_vector_basic")
    if span is None:
        raise AssertionError("vector decode helper definition no longer exists")
    path.write_text(original[: span[0]] + original[span[1] :], encoding="utf-8")
    _must_reject("removed static helper definition", source_root)

    source_root = _copy_source_only_fixture(temp_root / "sp-admission-effect")
    path = source_root / "core" / "t64_sp.c"
    original = path.read_text(encoding="utf-8")
    anchor = "  projected_active = &machine->sp.active;"
    if anchor not in original:
        raise AssertionError("SP DMA admission helper mutation anchor no longer exists")
    mutation = (
        "  if (machine->sp_dmem[0] == UINT8_C(0x42)) {\n"
        "    admission_out->status = T64_STATUS_BUS_DEVICE_REFUSED;\n"
        "    admission_out->refusal_reason = T64_RSP_REFUSAL_DMA_SPAN;\n"
        "    return admission_out->status;\n"
        "  }\n"
    )
    path.write_text(original.replace(anchor, mutation + anchor, 1), encoding="utf-8")
    _must_reject("anonymous DMEM-dependent SP admission-helper effect", source_root)

    for name in ("start_dma", "t64_sp_write_register",
                 "t64_sp_complete", "t64_sp_rsp_dma_commit"):
        source_root = _copy_source_only_fixture(temp_root / ("host-entry-" + name))
        path = source_root / "core" / "t64_sp.c"
        original = path.read_text(encoding="utf-8")
        span = _function_definition_span(original, name)
        if span is None:
            raise AssertionError("host SP entry mutation anchor no longer exists")
        at = original.index("{", span[0]) + 1
        mutation = (
            "\n  if (machine != NULL && machine->sp_dmem[0] == UINT8_C(0x42)) {\n"
            "    machine->sp_dmem[1] = UINT8_C(0x99);\n  }\n"
        )
        path.write_text(original[:at] + mutation + original[at:], encoding="utf-8")
        _must_reject("anonymous DMEM-dependent host SP entry effect", source_root)

    source_root = _copy_source_only_fixture(temp_root / "unreviewed-host-helper")
    path = source_root / "core" / "t64_sp.c"
    with path.open("a", encoding="utf-8") as source:
        source.write("\nuint32_t t64_sp_unreviewed_host_helper(void) { return 0u; }\n")
    _must_reject("unreviewed non-DMA-prefixed SP helper", source_root)

    source_root = _copy_source_only_fixture(temp_root / "added-sp-helper")
    path = source_root / "core" / "t64_sp.c"
    with path.open("a", encoding="utf-8") as source:
        source.write("\nbool t64_sp_rsp_dma_unreviewed(void) { return false; }\n")
    _must_reject("unreviewed SP DMA helper definition", source_root)

    source_root = _copy_source_only_fixture(temp_root / "removed-sp-helper")
    path = source_root / "core" / "t64_sp.c"
    original = path.read_text(encoding="utf-8")
    span = _function_definition_span(original, "t64_sp_rsp_dma_admission_refuse")
    if span is None:
        raise AssertionError("SP DMA admission helper definition no longer exists")
    path.write_text(original[: span[0]] + original[span[1] :], encoding="utf-8")
    _must_reject("removed SP DMA helper definition", source_root)

    # Plan 09-08: the state container source. Each setup first shows that the
    # unmodified fixture inspects clean, then applies one change that must be
    # rejected with its own finding.
    source_root = _copy_source_only_fixture(temp_root / "hidden-state-source")
    _assert_source_only_clean(source_root)
    (source_root / "core" / "t64_state_unreviewed.c").write_text(
        "int hidden_state_source;\n", encoding="utf-8"
    )
    _must_reject_naming(
        "hidden state source", source_root,
        "core: unreviewed t64_*.c production source(s): t64_state_unreviewed.c",
    )

    source_root = _copy_source_only_fixture(temp_root / "missing-state-source")
    state_source = source_root / "core" / "t64_state.c"
    if not state_source.is_file():
        raise AssertionError("the source-only fixture has no core/t64_state.c to delete")
    _assert_source_only_clean(source_root)
    state_source.unlink()
    _must_reject_naming(
        "missing state source", source_root,
        "core: canonical production source(s) missing: t64_state.c",
    )
    return 13


# (file, function, call text, label, expected finding when the call is gone)
RDRAM_WRITER_INVALIDATIONS = (
    ("core/t64_save.c", "t64_save_sram_dma_apply",
     "    t64_rdp_memory_coverage_invalidate(machine, dram_address, length);\n",
     "SRAM DMA coverage invalidation call removed",
     "core/t64_save.c :: t64_save_sram_dma_apply: accepted SRAM to RDRAM "
     "transfer bypasses coverage sidecar invalidation"),
    ("core/t64_save.c", "t64_save_sram_dma_apply",
     "    t64_cpu_link_invalidate_range(machine, dram_address, length);\n",
     "SRAM DMA LL-link invalidation call removed",
     "core/t64_save.c :: t64_save_sram_dma_apply: accepted SRAM to RDRAM "
     "transfer bypasses LL-link invalidation"),
    ("core/t64_si.c", "t64_si_complete_event",
     "    t64_rdp_memory_coverage_invalidate(machine, si->active_dram_address,\n"
     "                                       T64_PIF_RAM_BYTES);\n",
     "SI RD64B coverage invalidation call removed",
     "core/t64_si.c :: t64_si_complete_event: accepted RD64B completion "
     "bypasses coverage sidecar invalidation"),
    ("core/t64_si.c", "t64_si_complete_event",
     "    t64_cpu_link_invalidate_range(machine, si->active_dram_address,\n"
     "                                  T64_PIF_RAM_BYTES);\n",
     "SI RD64B LL-link invalidation call removed",
     "core/t64_si.c :: t64_si_complete_event: accepted RD64B completion "
     "bypasses LL-link invalidation"),
)


def _check_rdram_writer_invalidation(source_root: pathlib.Path,
                                     build_root: pathlib.Path) -> int:
    seeds = 0
    saved_digests = CHECKER.REVIEWED_BODY_DIGESTS
    for relative, function_name, call, label, expected in RDRAM_WRITER_INVALIDATIONS:
        path = source_root / relative
        original = path.read_text(encoding="utf-8")
        if original.count(call) != 1:
            raise AssertionError(f"{label} anchor no longer exists exactly once")
        mutated = original.replace(call, "", 1)
        path.write_text(mutated, encoding="utf-8")
        try:
            # (1) the pinned body digest rejects the mutated body
            _must_reject(label, source_root, build_root)
            # (2) a blind digest refresh to the mutated body does not hide it:
            # the guard still names the missing invalidation
            body = CHECKER.function_body(
                CHECKER.strip_c_comments_and_literals(mutated), function_name)
            if body is None:
                raise AssertionError(f"{label}: mutated body not found")
            key = f"{relative} :: {function_name}"
            CHECKER.REVIEWED_BODY_DIGESTS = dict(saved_digests)
            CHECKER.REVIEWED_BODY_DIGESTS[key] = CHECKER.hashlib.sha256(
                re.sub(r"\s+", "", body).encode()).hexdigest()
            _must_reject_naming(label + " (digest refreshed)", source_root, expected)
        finally:
            CHECKER.REVIEWED_BODY_DIGESTS = saved_digests
            path.write_text(original, encoding="utf-8")
        seeds += 1
    # the accepted baseline: the restored sources are clean again
    _assert_clean(source_root, build_root)
    return seeds


def _mutate_source(source_root: pathlib.Path, text: str) -> None:
    path = source_root / "core" / "t64_rsp.c"
    original = path.read_text(encoding="utf-8")
    anchor = "  instruction = rsp_read_imem_word(machine, pc);"
    if anchor not in original:
        raise AssertionError("source mutation anchor no longer exists")
    path.write_text(original.replace(anchor, text + "\n" + anchor, 1), encoding="utf-8")


def _restore_source(source_root: pathlib.Path) -> None:
    shutil.copy2(ROOT / "core" / "t64_rsp.c", source_root / "core" / "t64_rsp.c")


def _check_mutation_suite(temp_root: pathlib.Path) -> int:
    source_root, build_root = _copy_clean_fixture(temp_root)
    _assert_clean(source_root, build_root)
    seeds_run = 0

    for label, code in (
        ("unnamed DMEM signature early return",
         "  if (machine->sp_dmem[0] == 0x42u) { machine->rsp.gpr[1] = 7u; return status; }"),
        ("MicroCode_Signature task selector", "  if (MicroCode_Signature(machine)) return status;"),
        ("uCode_CRC case variation", "  if (uCode_CRC(machine) == 1u) return status;"),
        ("TASK_ID formatted selector", "  if (TASK_ID(machine) != 0u) return status;"),
        (
            "content-digest selection",
            "  if (machine->content_digest[0] != 0u) return status;",
        ),
        (
            "DPC profile-gated injected effect",
            "  if (machine->sp_dmem[0] == UINT8_C(0x42) &&\n"
            "      !t64_has_rdp_vi_profile(machine)) {\n"
            "    machine->rdp.dpc_start = UINT32_C(0x100);\n"
            "  }",
        ),
    ):
        _mutate_source(source_root, code)
        _must_reject(label, source_root, build_root)
        _restore_source(source_root)
        seeds_run += 1

    rsp_path = source_root / "core" / "t64_rsp.c"
    rsp_code = rsp_path.read_text(encoding="utf-8")
    callback = "token, t64_rsp_issue_event, &reservation"
    if callback not in rsp_code:
        raise AssertionError("scheduled RSP callback mutation anchor no longer exists")
    rsp_path.write_text(
        rsp_code.replace(callback, "token, t64_rsp_hLeReplacement, &reservation", 1),
        encoding="utf-8",
    )
    _must_reject("HLE replacement callback", source_root, build_root)
    _restore_source(source_root)
    seeds_run += 1

    # The checker strips prose and literals before inspecting code identifiers.
    rsp_path.write_text(
        '/* uCode_CRC microcode signature task id HLE */\n'
        'static const char * const prose_only = "microcode signature task id HLE";\n'
        + rsp_code,
        encoding="utf-8",
    )
    findings, _, _ = CHECKER.inspect_tree(source_root, build_root)
    if findings:
        raise AssertionError("comment/string-only words were treated as dispatch code")
    _restore_source(source_root)
    seeds_run += 1

    hidden_source = source_root / "core" / "t64_rsp_hle.c"
    hidden_source.write_text("int hidden_hle_source;\n", encoding="utf-8")
    _must_reject("hidden production source", source_root, build_root)
    hidden_source.unlink()
    seeds_run += 1

    hidden_rdp_source = source_root / "core" / "t64_rdp_unreviewed.c"
    hidden_rdp_source.write_text(
        "int hidden_rdp_source;\n", encoding="utf-8"
    )
    _must_reject("hidden RDP/VI source roster entry", source_root, build_root)
    hidden_rdp_source.unlink()
    seeds_run += 1

    roster_source = _copy_source_only_fixture(temp_root / "missing-rdp-roster")
    cmake_path = roster_source / "core" / "CMakeLists.txt"
    original_cmake = cmake_path.read_text(encoding="utf-8")
    roster_anchor = "add_library(t64_core STATIC\n  ${T64_CORE_SOURCES}\n"
    if roster_anchor not in original_cmake:
        raise AssertionError("t64_core RDP/VI source-roster anchor no longer exists")
    cmake_path.write_text(
        original_cmake.replace(
            roster_anchor, "add_library(t64_core STATIC\n", 1
        ),
        encoding="utf-8",
    )
    _must_reject("t64_core omits RDP/VI source roster", roster_source)
    seeds_run += 1

    rdp_path = source_root / "core" / "t64_rdp.c"
    original_rdp = rdp_path.read_text(encoding="utf-8")
    rdp_anchor = "rdp->fill_color = (uint32_t)word;"
    if rdp_anchor not in original_rdp:
        raise AssertionError("RDP fill-color body mutation anchor no longer exists")
    rdp_path.write_text(
        original_rdp.replace(
            rdp_anchor, "rdp->fill_color = (uint32_t)word ^ UINT32_C(1);", 1
        ),
        encoding="utf-8",
    )
    _must_reject("RDP fill production body mutation", source_root, build_root)
    rdp_path.write_text(original_rdp, encoding="utf-8")
    seeds_run += 1

    raster_path = source_root / "core" / "t64_rdp_raster.c"
    original_raster = raster_path.read_text(encoding="utf-8")
    raster_anchor = "machine->ram[(size_t)address] = (uint8_t)(color >> 8);"
    if raster_anchor not in original_raster:
        raise AssertionError("triangle raster store mutation anchor no longer exists")
    raster_path.write_text(
        original_raster.replace(
            raster_anchor,
            "machine->ram[(size_t)address] = (uint8_t)((color ^ UINT16_C(1)) >> 8);",
            1,
        ),
        encoding="utf-8",
    )
    _must_reject("triangle raster production body mutation", source_root, build_root)
    raster_path.write_text(original_raster, encoding="utf-8")
    seeds_run += 1

    tmem_path = source_root / "core" / "t64_rdp_tmem.c"
    original_tmem = tmem_path.read_text(encoding="utf-8")
    tmem_anchor = "tmem[(size_t)address] = (uint8_t)value;"
    if tmem_anchor not in original_tmem:
        raise AssertionError("TMEM store mutation anchor no longer exists")
    tmem_path.write_text(
        original_tmem.replace(
            tmem_anchor,
            "tmem[(size_t)address] = (uint8_t)(value ^ UINT32_C(1));",
            1,
        ),
        encoding="utf-8",
    )
    _must_reject("TMEM load production body mutation", source_root, build_root)
    tmem_path.write_text(original_tmem, encoding="utf-8")
    seeds_run += 1

    sample_span = _function_definition_span(
        original_tmem, "t64_rdp_tmem_triangle_pixel"
    )
    if sample_span is None:
        raise AssertionError("triangle TMEM sampler mutation anchor no longer exists")
    sample_at = original_tmem.index("{", sample_span[0]) + 1
    sample_mutation = (
        "\n  if (pixel_out != NULL) {\n"
        "    *pixel_out = UINT16_C(0xffff);\n"
        "    return true;\n"
        "  }\n"
    )
    tmem_path.write_text(
        original_tmem[:sample_at] + sample_mutation + original_tmem[sample_at:],
        encoding="utf-8",
    )
    _must_reject(
        "triangle texture sample injected-effect mutation", source_root, build_root
    )
    tmem_path.write_text(original_tmem, encoding="utf-8")
    seeds_run += 1

    copy_cycle_anchor = "((rdp->other_modes >> 52) & UINT64_C(3)) != 2u"
    if copy_cycle_anchor not in original_tmem:
        raise AssertionError("RDP copy-cycle validation anchor no longer exists")
    tmem_path.write_text(
        original_tmem.replace(
            copy_cycle_anchor,
            "((rdp->other_modes >> 52) & UINT64_C(3)) != 3u",
            1,
        ),
        encoding="utf-8",
    )
    _must_reject("RDP raw copy-cycle body mutation", source_root, build_root)
    tmem_path.write_text(original_tmem, encoding="utf-8")
    seeds_run += 1

    missing_tmem_source, missing_tmem_build = _copy_clean_fixture(
        temp_root / "missing-tmem-object"
    )
    tmem_object = (
        missing_tmem_build
        / "core"
        / "CMakeFiles"
        / "t64_core.dir"
        / "t64_rdp_tmem.c.o"
    )
    if not tmem_object.is_file():
        raise AssertionError("TMEM production object is missing from clean fixture")
    tmem_object.unlink()
    _must_reject(
        "missing TMEM object file", missing_tmem_source, missing_tmem_build
    )
    seeds_run += 1

    missing_raster_source, missing_raster_build = _copy_clean_fixture(
        temp_root / "missing-triangle-raster-object"
    )
    raster_object = (
        missing_raster_build
        / "core"
        / "CMakeFiles"
        / "t64_core.dir"
        / "t64_rdp_raster.c.o"
    )
    if not raster_object.is_file():
        raise AssertionError("triangle raster production object is missing from clean fixture")
    raster_object.unlink()
    _must_reject(
        "missing triangle raster object file",
        missing_raster_source,
        missing_raster_build,
    )
    seeds_run += 1

    pipeline_path = source_root / "core" / "t64_rdp_pipeline.c"
    original_pipeline = pipeline_path.read_text(encoding="utf-8")
    pipeline_span = _function_definition_span(
        original_pipeline, "t64_rdp_combine_pixel"
    )
    if pipeline_span is None:
        raise AssertionError("RDP combiner production body mutation anchor is missing")
    pipeline_body_at = original_pipeline.index("{", pipeline_span[0]) + 1
    pipeline_mutation = (
        "\n  if (rgba_out != NULL) {\n"
        "    *rgba_out = UINT32_C(0xdeadbeef);\n"
        "    return true;\n"
        "  }\n"
    )
    pipeline_path.write_text(
        original_pipeline[:pipeline_body_at]
        + pipeline_mutation
        + original_pipeline[pipeline_body_at:],
        encoding="utf-8",
    )
    _must_reject("RDP combiner injected effect", source_root, build_root)
    pipeline_path.write_text(original_pipeline, encoding="utf-8")
    seeds_run += 1

    sealed_body_mutations = (
        ("core/t64_rdp_pipeline.c", "t64_rdp_blend_pixel", "RDP blender injected effect"),
        ("core/t64_rdp_pipeline.c", "t64_rdp_memory_coverage_invalidate", "RDP coverage invalidation injected effect"),
        ("core/t64_rdp_raster.c", "t64_rdp_quantize_alpha5_v6", "RDP alpha quantizer body mutation"),
        ("core/t64_rdp_raster.c", "t64_rdp_triangle_render_row", "RDP raster coverage route body mutation"),
        ("core/t64_bus.c", "t64_bus_write", "CPU scalar coverage invalidation body mutation"),
        ("core/t64_bus.c", "t64_bus_write_masked", "CPU masked coverage invalidation body mutation"),
        ("core/t64_bus.c", "t64_bus_writeback_cache_line", "CPU cache writeback coverage invalidation body mutation"),
        ("core/t64_pi.c", "t64_pi_complete", "PI coverage invalidation body mutation"),
        ("core/t64_sp.c", "t64_sp_complete", "SP completion coverage invalidation body mutation"),
        ("core/t64_sp.c", "t64_sp_rsp_dma_commit", "SP RSP DMA coverage invalidation body mutation"),
        ("core/t64_vi.c", "t64_vi_event", "VI RGBA8888 scanout body mutation"),
        ("core/t64_vi.c", "render_filter_packet", "VI filtered renderer body mutation"),
        ("core/t64_vi.c", "vi_v8_event", "VI v8 field timing mutation"),
        ("core/t64_ai.c", "t64_ai_read_register", "AI write-only MMIO body mutation"),
        ("core/t64_ai.c", "t64_ai_event", "AI sample producer body mutation"),
        ("core/t64_scheduler.c", "event_can_dispatch", "AI scheduler admission body mutation"),
        ("core/t64_ai.c", "t64_audio_copy", "AI audio copy injected-effect mutation"),
        ("core/t64_bus.c", "decode_region", "bus decode-region injected-effect mutation"),
    )
    for relative, function_name, label in sealed_body_mutations:
        path = source_root / relative
        original = path.read_text(encoding="utf-8")
        span = _function_definition_span(original, function_name)
        if span is None:
            raise AssertionError(f"{label} anchor no longer exists")
        body_at = original.index("{", span[0]) + 1
        injection = (
            "\n  if (machine != NULL && machine->rdp_memory_coverage != NULL) {\n"
            "    machine->rdp_memory_coverage[0] ^= UINT8_C(1);\n"
            "  }\n"
        )
        path.write_text(original[:body_at] + injection + original[body_at:], encoding="utf-8")
        _must_reject(label, source_root, build_root)
        path.write_text(original, encoding="utf-8")
        seeds_run += 1

    # The family AI-device gate is sealed too: undoing it in a reviewed body
    # (back to the exact Phase 8 tuple predicate) must still be rejected.
    gate_reverts = (
        ("core/t64_ai.c", "t64_audio_info", "AI device gate revert in t64_audio_info"),
        ("core/t64_bus.c", "decode_region", "AI device gate revert in decode_region"),
    )
    for relative, function_name, label in gate_reverts:
        path = source_root / relative
        original = path.read_text(encoding="utf-8")
        span = _function_definition_span(original, function_name)
        if span is None:
            raise AssertionError(f"{label} anchor no longer exists")
        helper = "t64_has_ai_device("
        helper_at = original.find(helper, span[0], span[1])
        if helper_at < 0:
            raise AssertionError(f"{label} family gate no longer exists")
        path.write_text(
            original[:helper_at]
            + "t64_has_ai_profile("
            + original[helper_at + len(helper):],
            encoding="utf-8",
        )
        _must_reject(label, source_root, build_root)
        path.write_text(original, encoding="utf-8")
        seeds_run += 1

    # Plan 09-03: the three bus bodies edited for the SI region carry refreshed
    # pins. An injected effect in two of them, the SI region branch removed
    # from decode_region (the pre-SI body no longer equals the refreshed pin)
    # and an unreviewed extra source must all still be rejected.
    si_bus_mutations = (
        ("core/t64_bus.c", "t64_bus_write", "SI region bus write injected-effect mutation"),
        ("core/t64_bus.c", "decode_region", "SI region decode-region injected-effect mutation"),
    )
    for relative, function_name, label in si_bus_mutations:
        path = source_root / relative
        original = path.read_text(encoding="utf-8")
        span = _function_definition_span(original, function_name)
        if span is None:
            raise AssertionError(f"{label} anchor no longer exists")
        body_at = original.index("{", span[0]) + 1
        injection = (
            "\n  if (machine != NULL && machine->si.error) {\n"
            "    machine->si.dram_address ^= UINT32_C(8);\n"
            "  }\n"
        )
        path.write_text(original[:body_at] + injection + original[body_at:], encoding="utf-8")
        _must_reject(label, source_root, build_root)
        path.write_text(original, encoding="utf-8")
        seeds_run += 1

    bus_path = source_root / "core" / "t64_bus.c"
    original_bus = bus_path.read_text(encoding="utf-8")
    si_branch = (
        "  if (address >= T64_SI_BASE &&\n"
        "      address < T64_SI_BASE + T64_DEVICE_WINDOW_BYTES &&\n"
        "      t64_has_si_profile(machine)) {\n"
        "    return T64_BUS_REGION_SI;\n"
        "  }\n"
    )
    if original_bus.count(si_branch) != 1:
        raise AssertionError("SI region branch anchor no longer exists")
    bus_path.write_text(original_bus.replace(si_branch, "", 1), encoding="utf-8")
    _must_reject("SI region branch removed from decode_region", source_root, build_root)
    bus_path.write_text(original_bus, encoding="utf-8")
    seeds_run += 1

    extra_source = source_root / "core" / "t64_extra.c"
    extra_source.write_text("int unreviewed_extra_source;\n", encoding="utf-8")
    _must_reject("unreviewed extra core source file", source_root, build_root)
    extra_source.unlink()
    seeds_run += 1

    # Plan 09-04: the PI completion body and the bus decoder carry pins that
    # cover the SRAM directions and the SRAM region. An injected effect in
    # either, the SRAM region branch removed from decode_region (the pre-SRAM
    # body no longer equals the refreshed pin) and an unreviewed extra source
    # next to t64_save.c must all still be rejected.
    save_mutations = (
        ("core/t64_pi.c", "t64_pi_complete", "save PI completion injected-effect mutation"),
        ("core/t64_bus.c", "decode_region", "save decode-region injected-effect mutation"),
    )
    for relative, function_name, label in save_mutations:
        path = source_root / relative
        original = path.read_text(encoding="utf-8")
        span = _function_definition_span(original, function_name)
        if span is None:
            raise AssertionError(f"{label} anchor no longer exists")
        body_at = original.index("{", span[0]) + 1
        injection = (
            "\n  if (machine != NULL && machine->save.busy_until != 0u) {\n"
            "    machine->save.busy_until ^= UINT64_C(1);\n"
            "  }\n"
        )
        path.write_text(original[:body_at] + injection + original[body_at:], encoding="utf-8")
        _must_reject(label, source_root, build_root)
        path.write_text(original, encoding="utf-8")
        seeds_run += 1

    bus_path = source_root / "core" / "t64_bus.c"
    original_bus = bus_path.read_text(encoding="utf-8")
    sram_branch = (
        "  if (address >= T64_SRAM_BASE &&\n"
        "      address < T64_SRAM_BASE + T64_SAVE_SRAM_BYTES &&\n"
        "      t64_has_sram_save(machine)) {\n"
        "    return T64_BUS_REGION_SAVE_SRAM;\n"
        "  }\n"
    )
    if original_bus.count(sram_branch) != 1:
        raise AssertionError("SRAM region branch anchor no longer exists")
    bus_path.write_text(original_bus.replace(sram_branch, "", 1), encoding="utf-8")
    _must_reject("SRAM region branch removed from decode_region", source_root, build_root)
    bus_path.write_text(original_bus, encoding="utf-8")
    seeds_run += 1

    extra_save_source = source_root / "core" / "t64_extra_save.c"
    extra_save_source.write_text("int unreviewed_extra_save_source;\n", encoding="utf-8")
    _must_reject("unreviewed extra core save source file", source_root, build_root)
    extra_save_source.unlink()
    seeds_run += 1

    # Plan 09-10 (L4 WR-02): the two RDRAM writers outside the pinned PI body.
    # Deleting either invalidation call must fail the guard, once through the
    # body digest and once with the digest refreshed to the mutated body (so
    # the explicit token check is what rejects it).
    seeds_run += _check_rdram_writer_invalidation(source_root, build_root)

    depth_path = source_root / "core" / "t64_rdp_depth.c"
    original_depth = depth_path.read_text(encoding="utf-8")
    depth_anchor = "result_out->visible_word = z_compress(linear_z, delta_code);"
    if depth_anchor not in original_depth:
        raise AssertionError("RDP depth evaluate mutation anchor no longer exists")
    depth_path.write_text(
        original_depth.replace(
            depth_anchor,
            "result_out->visible_word = (uint16_t)(z_compress(linear_z, delta_code) ^ 1u);",
            1,
        ),
        encoding="utf-8",
    )
    _must_reject("RDP depth evaluate body mutation", source_root, build_root)
    depth_path.write_text(original_depth, encoding="utf-8")
    seeds_run += 1

    # Plan 13-10: the refreshed digests of apply_pending_command and
    # set_refusal are live; one added statement inside each body must fail.
    rdp_body_path = source_root / "core" / "t64_rdp.c"
    original_rdp_body = rdp_body_path.read_text(encoding="utf-8")
    for body_label, body_anchor in (
        ("apply_pending_command", "  if (opcode == RDP_OP_SET_Z_IMAGE) {\n"),
        ("set_refusal", "  machine->rdp.dpc_pipe_open = false;\n"),
    ):
        if original_rdp_body.count(body_anchor) != 1:
            raise AssertionError(f"{body_label} mutation anchor is not unique")
        rdp_body_path.write_text(
            original_rdp_body.replace(
                body_anchor, body_anchor + "  machine->rdp.copy_count++;\n", 1),
            encoding="utf-8",
        )
        _must_reject(f"RDP {body_label} body mutation", source_root, build_root)
        rdp_body_path.write_text(original_rdp_body, encoding="utf-8")
        seeds_run += 1

    # Plan 13-11: the refreshed digests of the four bodies edited for the
    # sp-break-resume-v1 policy are live; one added statement inside each
    # body must fail.
    for body_file, body_label, body_anchor, mutation_label in (
        ("t64_rsp.c", "t64_rsp_issue_event",
         "      /* sp-break-resume-v1: continue at the next architectural PC. */\n",
         "RSP t64_rsp_issue_event resume policy body mutation"),
        ("t64_sp.c", "write_rsp_status",
         "  bool clear_halt = (command & UINT32_C(0x1)) != 0u;\n",
         "SP write_rsp_status resume policy body mutation"),
        ("t64_sp.c", "t64_rsp_validate_status_command",
         "  bool set_single_step = (command & UINT32_C(0x40)) != 0u;\n",
         "SP t64_rsp_validate_status_command resume policy body mutation"),
        ("t64_sp.c", "t64_sp_write_register",
         "      if (t64_has_rsp_resume_policy(machine)) {\n",
         "SP t64_sp_write_register resume policy body mutation"),
    ):
        policy_path = source_root / "core" / body_file
        original_policy = policy_path.read_text(encoding="utf-8")
        if original_policy.count(body_anchor) != 1:
            raise AssertionError(f"{body_label} mutation anchor is not unique")
        policy_path.write_text(
            original_policy.replace(
                body_anchor, body_anchor + "  machine->tick++;\n", 1),
            encoding="utf-8",
        )
        _must_reject(mutation_label, source_root, build_root)
        policy_path.write_text(original_policy, encoding="utf-8")
        seeds_run += 1

    # Plan 13-12: the refreshed digests of the two bodies edited for the
    # sp-dma-beat-priority-v1 policy are live; one added statement inside each
    # body must fail.
    for body_file, body_label, body_anchor, mutation_label in (
        ("t64_rsp.c", "t64_rsp_issue_event",
         "\n  if (machine->rsp_observed_stall_reason ==\n",
         "RSP t64_rsp_issue_event beat policy body mutation"),
        ("t64_sp.c", "t64_sp_rsp_dma_preflight",
         "    machine->rsp_observed_stall_reason = T64_RSP_STALL_BANK_CONFLICT;\n",
         "SP t64_sp_rsp_dma_preflight beat policy body mutation"),
    ):
        beat_path = source_root / "core" / body_file
        original_beat = beat_path.read_text(encoding="utf-8")
        if original_beat.count(body_anchor) != 1:
            raise AssertionError(f"{body_label} mutation anchor is not unique")
        beat_path.write_text(
            original_beat.replace(
                body_anchor, body_anchor + "  machine->tick++;\n", 1),
            encoding="utf-8",
        )
        _must_reject(mutation_label, source_root, build_root)
        beat_path.write_text(original_beat, encoding="utf-8")
        seeds_run += 1

    # Plan 14-01: the refreshed digests of the two AI bodies edited for the
    # AUD-05 start interrupt are live; one added statement inside each body
    # must fail. The anchors include the predicate guard so each is unique.
    for body_label, body_anchor, mutation_label in (
        ("submit_dma",
         "\n    if (t64_has_ai_start_interrupt_policy(machine)) {\n",
         "AI submit_dma start interrupt body mutation"),
        ("activate_queued_descriptor",
         "  ai->phase_remainder = remainder;\n"
         "  if (t64_has_ai_start_interrupt_policy(machine)) {\n",
         "AI activate_queued_descriptor start interrupt body mutation"),
    ):
        start_path = source_root / "core" / "t64_ai.c"
        original_start = start_path.read_text(encoding="utf-8")
        if original_start.count(body_anchor) != 1:
            raise AssertionError(f"{body_label} mutation anchor is not unique")
        start_path.write_text(
            original_start.replace(
                body_anchor, body_anchor + "  machine->tick++;\n", 1),
            encoding="utf-8",
        )
        _must_reject(mutation_label, source_root, build_root)
        start_path.write_text(original_start, encoding="utf-8")
        seeds_run += 1

    # Plan 15-01: the refreshed digests of the nine t64_rdp.c bodies edited for
    # the DPC latch policy (VID-08) are live; one statement added before an
    # anchor line of each body must fail the checker, naming that body. The
    # anchors read the fetch bound or the predicate so each is unique.
    dpc_path = source_root / "core" / "t64_rdp.c"
    original_dpc = dpc_path.read_text(encoding="utf-8")
    for body_label, body_anchor, statement in (
        ("apply_pending_command",
         '  finish_if_idle(machine, next);\n',
         '  machine->tick++;\n'),
        ("command_span_valid",
         '  if (end > t64_rdp_fetch_bound(machine)) {\n',
         '  end ^= 0u;\n'),
        ("dpc_status_value",
         '  if (t64_has_dpc_latch_policy(machine) && rdp->dpc_pipe_open)\n',
         '  value ^= 0u;\n'),
        ("finish_if_idle",
         '  if (next >= t64_rdp_fetch_bound(machine) && !rdp->render_active &&\n',
         '  machine->tick++;\n'),
        ("handle_row",
         '    finish_if_idle(machine, next_command);\n',
         '    machine->tick++;\n'),
        ("schedule_next_committed",
         '  if (next >= t64_rdp_fetch_bound(machine)) return T64_STATUS_OK;\n',
         '  machine->tick++;\n'),
        ("t64_rdp_event",
         '    if (t64_has_dpc_latch_policy(machine)) rdp->dpc_pipe_open = false;\n',
         '    machine->tick++;\n'),
        ("t64_rdp_read_register",
         '  *value_out = value;\n',
         '  value ^= 0u;\n'),
        ("t64_rdp_write_register",
         '      if (rdp->dpc_start_valid && running) {\n',
         '      machine->tick++;\n'),
    ):
        if original_dpc.count(body_anchor) != 1:
            raise AssertionError(f"{body_label} mutation anchor is not unique")
        dpc_path.write_text(
            original_dpc.replace(body_anchor, statement + body_anchor, 1),
            encoding="utf-8",
        )
        _must_reject_naming(
            f"RDP {body_label} DPC latch body mutation",
            source_root,
            f"core/t64_rdp.c :: {body_label}: executable body changed; "
            "fetched-path review is required",
        )
        dpc_path.write_text(original_dpc, encoding="utf-8")
        seeds_run += 1

    # Plan 15-02: the refreshed digests of the two t64_rdp.c bodies edited for
    # the detached colour image and the RDP NoOp (VID-09) are live; one
    # statement added before an anchor line of each body must fail the checker,
    # naming that body. The anchors are the edited lines, so each is unique.
    image_path = source_root / "core" / "t64_rdp.c"
    original_image = image_path.read_text(encoding="utf-8")
    for body_label, seed_label, body_anchor, statement in (
        ("apply_pending_command", "detached image",
         '    valid_fill = (format == 0u && (size == 2u ||\n',
         '    width ^= 0u;\n'),
        ("supported_opcode", "NoOp",
         '    return (t64_has_rdp_noop_policy(machine) && opcode == RDP_OP_NOOP) ||\n',
         '    opcode ^= 0u;\n'),
    ):
        if original_image.count(body_anchor) != 1:
            raise AssertionError(f"{body_label} mutation anchor is not unique")
        image_path.write_text(
            original_image.replace(body_anchor, statement + body_anchor, 1),
            encoding="utf-8",
        )
        _must_reject_naming(
            f"RDP {body_label} {seed_label} body mutation",
            source_root,
            f"core/t64_rdp.c :: {body_label}: executable body changed; "
            "fetched-path review is required",
        )
        image_path.write_text(original_image, encoding="utf-8")
        seeds_run += 1

    # Plan 15-06: the refreshed digests of the three t64_rsp.c bodies edited for
    # the destination element bits and LDV element 4 (VID-10) are live; one
    # statement added before an anchor line of each body must fail the checker,
    # naming that body. The anchors are the edited lines, so each is unique.
    decode_path = source_root / "core" / "t64_rsp.c"
    original_decode = decode_path.read_text(encoding="utf-8")
    for body_label, seed_label, body_anchor, statement in (
        ("rsp_decode_divider", "destination element",
         '  effect->destination_lane = destination_element & UINT32_C(7);\n',
         '  lane = 0u;\n'),
        ("rsp_plan_vector_memory", "LDV element",
         '    if (element != 0u && element != 8u &&\n',
         '    element ^= 0u;\n'),
        ("t64_rsp_issue_event", "VMOV destination element",
         '      vmov_destination_lane = rd & UINT32_C(7);\n',
         '      machine->tick++;\n'),
    ):
        if original_decode.count(body_anchor) != 1:
            raise AssertionError(f"{body_label} mutation anchor is not unique")
        decode_path.write_text(
            original_decode.replace(body_anchor, statement + body_anchor, 1),
            encoding="utf-8",
        )
        _must_reject_naming(
            f"RSP {body_label} {seed_label} body mutation",
            source_root,
            f"core/t64_rsp.c :: {body_label}: executable body changed; "
            "fetched-path review is required",
        )
        decode_path.write_text(original_decode, encoding="utf-8")
        seeds_run += 1

    # Plan 15-07: the refreshed digest of rsp_decode_vector_multiply (VSAR raw
    # slices and the 48-bit accumulator rule, VID-10) is live; one statement
    # added before the edited family branch line must fail the checker naming
    # that body.
    multiply_anchor = '      next_accumulator = (uint64_t)term & RSP_ACCUMULATOR_MASK;\n'
    if original_decode.count(multiply_anchor) != 1:
        raise AssertionError("rsp_decode_vector_multiply mutation anchor is not unique")
    decode_path.write_text(
        original_decode.replace(multiply_anchor, '      term ^= 0;\n' + multiply_anchor, 1),
        encoding="utf-8",
    )
    _must_reject_naming(
        "RSP rsp_decode_vector_multiply VSAR raw slice and accumulator rule body mutation",
        source_root,
        "core/t64_rsp.c :: rsp_decode_vector_multiply: executable body changed; "
        "fetched-path review is required",
    )
    decode_path.write_text(original_decode, encoding="utf-8")
    seeds_run += 1

    # Plan 15-13: the refreshed digest of t64_rdp_triangle_render_row (the
    # family edge rule for edge-only triangles, VID-10) is live; one statement
    # added before the edited flag line must fail the checker naming that body.
    raster_path = source_root / "core" / "t64_rdp_raster.c"
    original_raster = raster_path.read_text(encoding="utf-8")
    raster_anchor = '  major_left_flag = family_edges ? UINT64_C(1) : UINT64_C(0);\n'
    if original_raster.count(raster_anchor) != 1:
        raise AssertionError("t64_rdp_triangle_render_row mutation anchor is not unique")
    raster_path.write_text(
        original_raster.replace(raster_anchor, '  major_left_flag ^= 0u;\n' + raster_anchor, 1),
        encoding="utf-8",
    )
    _must_reject_naming(
        "RDP t64_rdp_triangle_render_row family edge rule body mutation",
        source_root,
        "core/t64_rdp_raster.c :: t64_rdp_triangle_render_row: executable body changed; "
        "fetched-path review is required",
    )
    raster_path.write_text(original_raster, encoding="utf-8")
    seeds_run += 1

    # Plans 17-24 and 17-27: the Phase 17 PIF RAM window (bus) and the per-beat
    # zero-read model (SP) carry refreshed pins. One injected statement in each
    # refreshed body must still fail the checker naming that body, so a pin that
    # silently stops tracking the body is caught.
    phase17_bodies = (
        ("core/t64_bus.c", "decode_region"),
        ("core/t64_bus.c", "t64_bus_write"),
        ("core/t64_bus.c", "t64_bus_write_masked"),
        ("core/t64_sp.c", "decode_descriptor"),
        ("core/t64_sp.c", "t64_sp_rsp_dma_preflight"),
        ("core/t64_sp.c", "t64_sp_rsp_dma_commit"),
        ("core/t64_sp.c", "t64_sp_complete"),
        ("core/t64_sp.c", "phase17_zero_read_transfer"),
    )
    for relative, function_name in phase17_bodies:
        path = source_root / relative
        original = path.read_text(encoding="utf-8")
        span = _function_definition_span(original, function_name)
        if span is None:
            raise AssertionError(f"Phase 17 {function_name} anchor no longer exists")
        body_at = original.index("{", span[0]) + 1
        path.write_text(
            original[:body_at] + "\n  (void)0;\n" + original[body_at:],
            encoding="utf-8",
        )
        _must_reject_naming(
            f"Phase 17 {function_name} injected-effect mutation",
            source_root,
            f"{relative} :: {function_name}: executable body changed; "
            "fetched-path review is required",
        )
        path.write_text(original, encoding="utf-8")
        seeds_run += 1

    # Removing the Phase 17 PIF RAM branch from decode_region leaves the
    # pre-17-24 body, which no longer equals the refreshed pin.
    pif_branch = (
        "  if (address >= T64_PIF_RAM_BASE && address < T64_PIF_END &&\n"
        "      (is_phase17_profile(&machine->profile) ||\n"
        "       t64i_is_retail_profile(&machine->profile))) {\n"
        "    return T64_BUS_REGION_PIF_RAM;\n"
        "  }\n"
    )
    bus_path = source_root / "core" / "t64_bus.c"
    original_bus = bus_path.read_text(encoding="utf-8")
    if original_bus.count(pif_branch) != 1:
        raise AssertionError("Phase 17 PIF RAM branch anchor is not unique")
    bus_path.write_text(original_bus.replace(pif_branch, "", 1), encoding="utf-8")
    _must_reject_naming(
        "Phase 17 PIF RAM branch removed from decode_region",
        source_root,
        "core/t64_bus.c :: decode_region: executable body changed; "
        "fetched-path review is required",
    )
    bus_path.write_text(original_bus, encoding="utf-8")
    seeds_run += 1

    missing_pipeline_source, missing_pipeline_build = _copy_clean_fixture(
        temp_root / "missing-rdp-combiner-object"
    )
    pipeline_object = (
        missing_pipeline_build
        / "core"
        / "CMakeFiles"
        / "t64_core.dir"
        / "t64_rdp_pipeline.c.o"
    )
    if not pipeline_object.is_file():
        raise AssertionError("RDP combiner production object is missing from clean fixture")
    pipeline_object.unlink()
    _must_reject(
        "missing RDP combiner object file",
        missing_pipeline_source,
        missing_pipeline_build,
    )
    seeds_run += 1

    missing_depth_source, missing_depth_build = _copy_clean_fixture(
        temp_root / "missing-rdp-depth-object"
    )
    depth_object = (
        missing_depth_build
        / "core"
        / "CMakeFiles"
        / "t64_core.dir"
        / "t64_rdp_depth.c.o"
    )
    if not depth_object.is_file():
        raise AssertionError("RDP depth production object is missing from clean fixture")
    depth_object.unlink()
    _must_reject("missing RDP depth object file", missing_depth_source,
                 missing_depth_build)
    seeds_run += 1

    bus_path = source_root / "core" / "t64_bus.c"
    original_bus = bus_path.read_text(encoding="utf-8")
    bus_anchor = "address < T64_DP_BASE + UINT32_C(0x20)"
    if bus_anchor not in original_bus:
        raise AssertionError("DPC counter bus-window mutation anchor no longer exists")
    bus_path.write_text(
        original_bus.replace(
            bus_anchor, "address < T64_DP_BASE + UINT32_C(0x10)", 1
        ),
        encoding="utf-8",
    )
    _must_reject("DPC counter bus-window body mutation", source_root, build_root)
    bus_path.write_text(original_bus, encoding="utf-8")
    seeds_run += 1

    softfloat_sources = source_root / "core" / "softfloat" / "sources.cmake"
    original_softfloat_sources = softfloat_sources.read_text(encoding="utf-8")
    header_anchor = ")\nset(T64_SOFTFLOAT_HEADERS"
    if header_anchor not in original_softfloat_sources:
        raise AssertionError("softfloat source mutation anchor no longer exists")
    softfloat_sources.write_text(
        original_softfloat_sources.replace(
            header_anchor,
            '  "${CMAKE_CURRENT_LIST_DIR}/t64_rsp_hle.c"\n' + header_anchor,
            1,
        ),
        encoding="utf-8",
    )
    (source_root / "core" / "softfloat" / "t64_rsp_hle.c").write_text(
        "int hidden_softfloat_hle_source;\n", encoding="utf-8"
    )
    _must_reject("hidden softfloat source", source_root, build_root)
    softfloat_sources.write_text(original_softfloat_sources, encoding="utf-8")
    (source_root / "core" / "softfloat" / "t64_rsp_hle.c").unlink()
    seeds_run += 1

    ninja_path = build_root / "build.ninja"
    original_ninja = ninja_path.read_text(encoding="utf-8")
    archive_line = next(
        line for line in original_ninja.splitlines()
        if line.startswith("build core/libt64_core.a:")
    )
    hidden_object = "core/CMakeFiles/t64_core.dir/t64_rsp_hle.c.o"
    ninja_path.write_text(
        original_ninja.replace(
            archive_line, archive_line + " " + hidden_object, 1
        ),
        encoding="utf-8",
    )
    hidden_object_path = build_root / hidden_object
    hidden_object_path.parent.mkdir(parents=True, exist_ok=True)
    hidden_object_path.write_bytes(b"injected object edge\n")
    _must_reject("hidden archive object", source_root, build_root)
    ninja_path.write_text(original_ninja, encoding="utf-8")
    hidden_object_path.unlink()
    seeds_run += 1

    orphan_object = (
        build_root / "core" / "CMakeFiles" / "t64_core.dir" / "t64_rsp_hle.c.o"
    )
    orphan_object.write_bytes(b"unlisted object\n")
    _must_reject("hidden object file", source_root, build_root)
    orphan_object.unlink()
    seeds_run += 1

    rsp_target = "core/CMakeFiles/t64_core.dir/t64_rsp.c.o"
    ninja_path.write_text(
        archive_line.replace(" " + rsp_target, "", 1)
        + "\n"
        + "\n".join(
            line for line in original_ninja.splitlines()
            if not line.startswith("build core/libt64_core.a:")
        ),
        encoding="utf-8",
    )
    _must_reject("missing canonical archive object", source_root, build_root)
    ninja_path.write_text(original_ninja, encoding="utf-8")
    seeds_run += 1

    # Every seed restored what it mutated. Plan 09-10 found that the RDP fill
    # seed had left core/t64_rdp.c mutated for every later seed since plan
    # 07-01, so each later seed was also rejected for the leftover finding and a
    # guard regression would have been masked. The clean check fails on such a
    # leftover, and a control proves it can fail.
    _assert_clean(source_root, build_root)
    leak_path = source_root / "core" / "t64_rdp.c"
    leak_original = leak_path.read_text(encoding="utf-8")
    leak_anchor = "rdp->fill_color = (uint32_t)word;"
    if leak_anchor not in leak_original:
        raise AssertionError("leftover-mutation control anchor no longer exists")
    leak_path.write_text(
        leak_original.replace(leak_anchor, leak_anchor + " /* leftover */ rdp->fill_color ^= 1u;", 1),
        encoding="utf-8",
    )
    try:
        _assert_clean(source_root, build_root)
    except AssertionError:
        pass
    else:
        raise AssertionError("a leftover mutation was accepted by the clean check")
    finally:
        leak_path.write_text(leak_original, encoding="utf-8")
    _assert_clean(source_root, build_root)

    for path in (source_root / "core").glob("t64_*.c"):
        path.unlink()
    _must_reject("zero production sources", source_root, build_root)
    seeds_run += 1

    require_nonzero_count(seeds_run, "mutation seed")
    seeds_run += _check_helper_inventory_mutations(temp_root / "helper-inventory")
    deletion_source, deletion_build = _copy_clean_fixture(temp_root / "si-pin-deletions")
    _check_si_pin_deletions(deletion_source, deletion_build)
    if seeds_run != len(MUTATION_SEEDS):
        raise AssertionError(
            f"mutation seed count mismatch: ran={seeds_run} declared={len(MUTATION_SEEDS)}"
        )
    try:
        require_nonzero_count(0, "mutation seed")
    except AssertionError:
        pass
    else:
        raise AssertionError("zero-mutation-seed control was accepted")
    return seeds_run


def _check_guest_controls() -> None:
    binary = BUILD / "core" / "test_rsp_fuzz"
    if not binary.is_file():
        raise AssertionError("built test_rsp_fuzz binary is missing")
    result = subprocess.run(
        [str(binary), "--no-hle-controls"],
        cwd=ROOT,
        check=False,
        capture_output=True,
        text=True,
        timeout=20,
    )
    if result.returncode != 0:
        raise AssertionError(
            "fetched no-HLE guest controls failed: "
            + result.stdout[-1000:]
            + result.stderr[-1000:]
        )
    required = (
        "same fetched LW program and initial RSP state produced data-dependent results",
        "unsupported fetched opcode refused with complete RSP/SP state preserved",
    )
    for phrase in required:
        if phrase not in result.stdout:
            raise AssertionError(f"fetched no-HLE control output omitted {phrase!r}")
    log_path = BUILD / "05-08-task2-no-hle-guest-controls.log"
    log_path.write_text(result.stdout, encoding="utf-8")


def main() -> int:
    findings, evidence, scanned = CHECKER.inspect_tree(ROOT, BUILD)
    require_nonzero_count(scanned, "scanned production source")
    if findings:
        for finding in findings:
            print(f"FAIL: {finding}", file=sys.stderr)
        return 1

    with tempfile.TemporaryDirectory(prefix="t64-rsp-no-hle-") as temporary:
        seeds_run = _check_mutation_suite(pathlib.Path(temporary))
    _check_guest_controls()
    print(f"PASS: repo.rsp-no-hle scanned={scanned} mutation_seeds={seeds_run}")
    for item in evidence:
        print(f"route: {item}")
    print("controls: same-program/different-content and unsupported fetched-opcode refusal passed")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, subprocess.SubprocessError, AssertionError) as error:
        print(f"FAIL: repo.rsp-no-hle: {error}", file=sys.stderr)
        raise SystemExit(1)
