#!/bin/sh
# Builds the three Phase 13 queue tracer ROMs from fixtures/qtrace/qtrace.S.
# Provenance: a copy of scripts/build-composite-fixture.sh (same pinned asset, payload,
# Binutils and packer source hashes, same prerequisite and layout checks) with its own
# source list, stems and metadata schema, plus the embedded pinned queue kernel segments
# (built by scripts/build-ucode.sh into the ignored build directory) and a build-time
# cross-check of the kernel symbol offsets against the contract. The earlier builders are
# not modified. Distributed under the repository license (Apache-2.0).
#
# Modes: --build (assemble, link, pack the three ROMs), --qualify (identity of the built
# ROMs against their manifest rows). The ROMs are build-only: each embeds the Unlicense
# microcode and the IPL3 asset, so they are never committed or uploaded.
set -eu

ROOT=$(CDPATH= cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"

BOOT=build/fixtures/ipl3_compat.z64
PAYLOAD=build/fixtures/ipl3_compat.payload.bin
TOOL_DIR=build/tools/install/bin
STAMP=build/tools/qualified-host-tools.json
PACKER=build/fixtures/t64_rom_pack
AS=${T64_MIPS_AS:-$TOOL_DIR/mips64-elf-as}
LD=${T64_MIPS_LD:-$TOOL_DIR/mips64-elf-ld}
OBJCOPY=${T64_MIPS_OBJCOPY:-$TOOL_DIR/mips64-elf-objcopy}
OBJDUMP=${T64_MIPS_OBJDUMP:-$TOOL_DIR/mips64-elf-objdump}

ASSET_SHA256=f522db2e31a701f82597f399e76d55c9487760d015aff9d90176b463ae39a068
PAYLOAD_SHA256=f716a90b1d36ec4253d096790791256d3543455e54473a755ff8c3d1199b15d5
BINUTILS_SHA256=c50c0e7f9cb188980e2cc97e4537626b1672441815587f1eab69d2a1bfbef5d2

# The accepted stem and its two one-defsym controls (the same source).
UCODE_PIN=98154dafd5ac50e74ee09a5de1035d24a53f54f0
UCODE_OUT=build/fixtures/ucode/$UCODE_PIN/out
NM=${T64_MIPS_NM:-$TOOL_DIR/mips64-elf-nm}

# stem and manifest id pairs (a variant is the same source with one assembler symbol)
QTRACE_STEMS='phase13-qtrace-s32k phase13-qtrace-wrong-overlay-s32k phase13-qtrace-single-flush-s32k'
manifest_id() {
    case $1 in
        phase13-qtrace-s32k) printf 'qtrace-rom\n' ;;
        phase13-qtrace-wrong-overlay-s32k) printf 'qtrace-wrong-overlay-rom\n' ;;
        phase13-qtrace-single-flush-s32k) printf 'qtrace-single-flush-rom\n' ;;
        *) die "unknown stem $1" ;;
    esac
}

die() { printf 'error: %s\n' "$*" >&2; exit 1; }
sha256_stream() {
    if command -v shasum >/dev/null 2>&1; then
        shasum -a 256 | awk '{print $1}'
    elif command -v sha256sum >/dev/null 2>&1; then
        sha256sum | awk '{print $1}'
    else
        die 'shasum or sha256sum is required'
    fi
}
sha256_file() { sha256_stream < "$1"; }
file_size() { wc -c < "$1" | tr -d '[:space:]'; }
tool_version() { "$1" --version 2>&1 | sed -n '1p'; }

verify_prerequisites() {
    [ -f "$BOOT" ] && [ ! -L "$BOOT" ] || die 'pinned openIPL3 asset is absent or not a regular file'
    [ -f "$PAYLOAD" ] && [ ! -L "$PAYLOAD" ] || die 'pinned openIPL3 payload is absent or not a regular file'
    [ "$(file_size "$BOOT")" = 4096 ] || die 'pinned openIPL3 asset has the wrong size'
    [ "$(sha256_file "$BOOT")" = "$ASSET_SHA256" ] || die 'pinned openIPL3 asset hash mismatch'
    [ "$(file_size "$PAYLOAD")" = 4032 ] || die 'pinned openIPL3 payload has the wrong size'
    [ "$(sha256_file "$PAYLOAD")" = "$PAYLOAD_SHA256" ] || die 'pinned openIPL3 payload hash mismatch'
    [ -f "$STAMP" ] || die 'qualified host tool receipt is absent'
    for tool in "$AS" "$LD" "$OBJCOPY" "$OBJDUMP"; do
        [ -x "$tool" ] || die "qualified host tool is unavailable: $tool"
    done
    jq -e --arg as "$(sha256_file "$AS")" --arg ld "$(sha256_file "$LD")" \
        --arg oc "$(sha256_file "$OBJCOPY")" --arg od "$(sha256_file "$OBJDUMP")" \
        --arg binutils "$BINUTILS_SHA256" \
        '.source.sha256 == $binutils and .tools.as.sha256 == $as and
         .tools.ld.sha256 == $ld and .tools.objcopy.sha256 == $oc and
         .tools.objdump.sha256 == $od' "$STAMP" >/dev/null || \
        die 'qualified host tool hashes differ from the saved receipt'
    [ "$(tool_version "$AS")" = 'GNU assembler (GNU Binutils) 2.45' ] || die 'unexpected MIPS assembler version'
    [ "$(tool_version "$LD")" = 'GNU ld (GNU Binutils) 2.45' ] || die 'unexpected MIPS linker version'
    [ "$(tool_version "$OBJCOPY")" = 'GNU objcopy (GNU Binutils) 2.45' ] || die 'unexpected MIPS objcopy version'
    [ "$(tool_version "$OBJDUMP")" = 'GNU objdump (GNU Binutils) 2.45' ] || die 'unexpected MIPS objdump version'
    "$AS" --version 2>&1 | grep -F 'mips64-elf' >/dev/null || die 'assembler target is not mips64-elf'
    "$LD" -V 2>&1 | grep -F 'elf32ebmip' >/dev/null || die 'linker lacks elf32ebmip'
    "$OBJCOPY" --info 2>&1 | grep -F 'elf32-bigmips' >/dev/null || die 'objcopy lacks big-endian MIPS output'
    "$OBJDUMP" --info 2>&1 | grep -F 'elf32-bigmips' >/dev/null || die 'objdump lacks big-endian MIPS support'
    [ "$(sha256_file tools/fixture/t64_rom_pack.c)" = \
        d91119ded68875c08342a088050c820ab47d885ea9f05b8e835de8fe0a6c2a93 ] || \
        die 'ROM packer source differs from its qualified source pin'
    [ "$(sha256_file tools/common/t64_sha256.c)" = \
        de587155f2c10e3a5c8cc9814f9c14cbe485bc20554ea725bbe73b914e053940 ] || \
        die 'ROM packer hash source differs from its qualified source pin'
    [ -x "$PACKER" ] || die 'qualified ROM packer executable is unavailable'
    [ -x "$NM" ] || die "qualified host tool is unavailable: $NM"
    grep -q "^PIN=$UCODE_PIN\$" scripts/build-ucode.sh || die 'microcode pin differs from scripts/build-ucode.sh'
    for seg in rsp_queue.text.bin rsp_queue.data.bin; do
        [ -f "$UCODE_OUT/$seg" ] && [ ! -L "$UCODE_OUT/$seg" ] || die "built kernel segment is absent: $seg"
    done
    [ -f "$UCODE_OUT/work/queue.elf" ] || die 'built kernel ELF is absent'
    sh scripts/build-ucode.sh --qualify >/dev/null || die 'built kernel segments differ from their recorded digests'
}

# The oracle script and the input script are not inputs of the ROM bytes, so
# they are left out and can gain modes without moving the manifest rows.
source_content_sha256() {
    cat fixtures/qtrace/qtrace.S fixtures/qtrace/qtrace.ld fixtures/qtrace/qtrace_layout.inc \
        "$UCODE_OUT/rsp_queue.text.bin" "$UCODE_OUT/rsp_queue.data.bin" \
        tools/fixture/t64_rom_pack.c tools/common/t64_sha256.c \
        tools/common/t64_sha256.h scripts/build-qtrace-fixture.sh | sha256_stream
}

linked_symbol() {
    symbol=$1
    elf=$2
    hex=$("$OBJDUMP" -t "$elf" | awk -v sym="$symbol" '$NF == sym { print $1 }')
    [ -n "$hex" ] || die "linked fixture is missing symbol $symbol"
    printf '0x%s\n' "$hex"
}

# Generated symbol include: offsets from nm of the kernel ELF, cross-checked against the
# contract offsets (the build fails when the pinned kernel does not match the contract).
kernel_symbol_offset() {
    name=$1
    base=$2
    hex=$("$NM" "$UCODE_OUT/work/queue.elf" | awk -v sym="$name" '$3 == sym { print $1 }')
    [ -n "$hex" ] || die "kernel ELF is missing symbol $name"
    printf '%s\n' "$((0x$hex - base))"
}

write_symbol_include() {
    out=$1
    check_one() {
        label=$1
        symbol=$2
        base=$3
        want=$4
        got=$(kernel_symbol_offset "$symbol" "$base")
        [ "$got" -eq "$want" ] || die "kernel symbol $symbol is at $got, the contract says $want"
        printf '.set %s, 0x%03X\n' "$label" "$got" >> "$out"
    }
    : > "$out"
    check_one QT_SYM_WAKEUP wakeup $((0xa4001000)) $((0x018))
    check_one QT_SYM_ASSERT_FAILED assertion_failed $((0xa4001000)) $((0x27C))
    check_one QT_SYM_CMD_TABLE RSPQ_INTERNAL_COMMAND_TABLE $((0xa4000000)) $((0x1E8))
    check_one QT_SYM_RDRAM_PTR RSPQ_RDRAM_PTR $((0xa4000000)) $((0x0E0))
    check_one QT_SYM_POINTER_STACK RSPQ_POINTER_STACK $((0xa4000000)) $((0x058))
    check_one QT_SYM_CURRENT_OVL RSPQ_CURRENT_OVL $((0xa4000000)) $((0x0E4))
    check_one QT_SYM_OVERLAY_TABLE RSPQ_OVERLAY_TABLE $((0xa4000000)) $((0x008))
}

build_variant() {
    output_dir=$1
    stem=$2
    source=$3
    script=$4
    defsyms=$5
    object="$output_dir/$stem.o"
    elf="$output_dir/$stem.elf"
    flat="$output_dir/$stem.payload.bin"
    rom="$output_dir/$stem.z64"
    set -- -32 -mips3 -EB -I fixtures/qtrace -I "$UCODE_OUT" -I "$output_dir"
    for defsym in $defsyms; do
        set -- "$@" --defsym "$defsym=1"
    done
    "$AS" "$@" -o "$object" "$source"
    "$LD" -m elf32ebmip -EB -T "$script" -o "$elf" "$object"
    "$OBJCOPY" -O binary "$elf" "$flat"
    [ -s "$flat" ] || die "linked $stem payload is empty"
    entry=$("$OBJDUMP" -f "$elf" | awk '$1 == "start" && $2 == "address" { print $3 }')
    clock=$(linked_symbol __t64_rom_clock "$elf")
    crc2=$(linked_symbol __t64_rom_crc2 "$elf")
    [ "$entry" = 0x80000400 ] || die "unexpected linked $stem entry: $entry"
    [ "$clock" = 0x0000000f ] || die "unexpected linked $stem clock: $clock"
    [ "$crc2" = 0x00000000 ] || die "unexpected linked $stem CRC2 policy: $crc2"
    completion=$(linked_symbol t64_qtrace_completion "$elf")
    "$OBJDUMP" -d "$elf" | awk -v pc="${completion#0x}:" '$1 == pc { print $3; exit }' \
        | grep -x break >/dev/null || die "linked $stem completion is not a break"
    printf '%s\n' "$completion" > "$output_dir/$stem.completion"
    "$PACKER" --pack --boot "$BOOT" --payload "$flat" --output "$rom" \
        --entry "$entry" --clock "$clock" --crc2 "$crc2"
    packed_payload="$output_dir/$stem.packed-payload.bin"
    embedded_ipl3="$output_dir/$stem.embedded-ipl3.bin"
    dd if="$rom" of="$packed_payload" bs=1 skip=4096 \
        count="$(file_size "$flat")" 2>/dev/null
    dd if="$rom" of="$embedded_ipl3" bs=1 skip=64 count=4032 2>/dev/null
    cmp "$flat" "$packed_payload" >/dev/null || die "packer changed $stem payload bytes"
    cmp "$PAYLOAD" "$embedded_ipl3" >/dev/null || die "packer changed pinned IPL3 bytes in $stem"
    rm -f "$packed_payload" "$embedded_ipl3"
}

write_metadata() {
    output_dir=$1
    stem=$2
    source_hash=$(source_content_sha256)
    jq -n --arg source_hash "$source_hash" \
        --arg rom_sha "$(sha256_file "$output_dir/$stem.z64")" \
        --arg payload_sha "$(sha256_file "$output_dir/$stem.payload.bin")" \
        --arg elf_sha "$(sha256_file "$output_dir/$stem.elf")" \
        --arg as_sha "$(sha256_file "$AS")" --arg ld_sha "$(sha256_file "$LD")" \
        --arg objcopy_sha "$(sha256_file "$OBJCOPY")" \
        --arg objdump_sha "$(sha256_file "$OBJDUMP")" \
        --arg asset_sha "$ASSET_SHA256" --arg payload_ipl3_sha "$PAYLOAD_SHA256" \
        --argjson rom_size "$(file_size "$output_dir/$stem.z64")" \
        --argjson payload_size "$(file_size "$output_dir/$stem.payload.bin")" \
        --arg completion "$(cat "$output_dir/$stem.completion")" \
        '{schema:"t64.phase13-qtrace-fixture-build.v1",source_content_sha256:$source_hash,
          rom_sha256:$rom_sha,rom_size:$rom_size,payload_sha256:$payload_sha,
          payload_size:$payload_size,elf_sha256:$elf_sha,entry_pc:"0x80000400",completion_pc:$completion,
          openipl3_asset_sha256:$asset_sha,openipl3_payload_sha256:$payload_ipl3_sha,
          tool_sha256:{as:$as_sha,ld:$ld_sha,objcopy:$objcopy_sha,objdump:$objdump_sha}}' \
        > "$output_dir/$stem.build.json"
}

# A hash proves identity, not rights: the built ROM identity of each stem must
# equal its manifest row (id, SHA-256 and size).
check_manifest_identities() {
    for stem in $QTRACE_STEMS; do
        id=$(manifest_id "$stem")
        expected=$(jq -r --arg id "$id" \
            '.entries[] | select(.id == $id) | "\(.sha256) \(.size)"' \
            fixtures/manifest.json)
        [ -n "$expected" ] || die "manifest row is absent for $id"
        actual="$(sha256_file "build/fixtures/$stem.z64") $(file_size "build/fixtures/$stem.z64")"
        [ "$actual" = "$expected" ] || \
            die "ROM identity of $stem differs from its manifest row"
    done
}

run_build() {
    staging="build/fixtures/.phase13-qtrace-stage.$$"
    cleanup() { rm -rf "$staging"; }
    mkdir -p "$staging"
    trap cleanup EXIT HUP INT TERM
    write_symbol_include "$staging/qtrace_symbols.inc"
    build_variant "$staging" phase13-qtrace-s32k \
        fixtures/qtrace/qtrace.S fixtures/qtrace/qtrace.ld ''
    build_variant "$staging" phase13-qtrace-wrong-overlay-s32k \
        fixtures/qtrace/qtrace.S fixtures/qtrace/qtrace.ld QTRACE_WRONG_OVERLAY
    build_variant "$staging" phase13-qtrace-single-flush-s32k \
        fixtures/qtrace/qtrace.S fixtures/qtrace/qtrace.ld QTRACE_SINGLE_FLUSH
    for stem in $QTRACE_STEMS; do
        write_metadata "$staging" "$stem"
        mv "$staging/$stem.z64" "build/fixtures/$stem.z64"
        mv "$staging/$stem.elf" "build/fixtures/$stem.elf"
        mv "$staging/$stem.payload.bin" "build/fixtures/$stem.payload.bin"
        mv "$staging/$stem.build.json" "build/fixtures/$stem.json"
    done
    trap - EXIT HUP INT TERM
    cleanup
}

verify_prerequisites
case "${1:-}" in
    --build)
        run_build
        ;;
    --qualify)
        for stem in $QTRACE_STEMS; do
            [ -s "build/fixtures/$stem.z64" ] || die 'generated Phase 13 qtrace fixtures are absent'
        done
        check_manifest_identities
        printf '%s\n' 'qualified Phase 13 qtrace fixture prerequisites and generated payloads'
        ;;
    *)
        printf '%s\n' 'usage: sh scripts/build-qtrace-fixture.sh --build|--qualify' >&2
        exit 2
        ;;
esac
