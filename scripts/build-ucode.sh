#!/bin/sh
# Fetch, verify and (from plan 13-05) build the pinned libdragon RSP microcode sources.
#
# Only the 14 named text files are requested, one by one, by raw URL at a pinned commit; the
# set is staged, verified as a whole (regular file, no symlink, size, sha256, no extra entry
# of any kind) and only then renamed into the ignored directory build/fixtures/ucode/<pin>/src.
# Nothing fetched is ever tracked, copied into build/evidence or listed for upload. A bad
# existing directory is refused, never repaired.
#
# Modes (several may be given, they run in order):
#   --fetch           fetch into the destination when absent; verify an existing one
#   --verify          read-only whole-set verification of the destination
#   --check-manifest  the literal list below must equal the ucode-src-* rows of fixtures/manifest.json
#   --check-tracked   no tracked file may have the sha256 of a corpus file
#   --build           --fetch, then --verify, compile the three microcodes (recipe below), write the stamp
#   --qualify         read-only: built segment sizes and digests against the literal table
#   --selftest-build  size, prefix (and from task 4 register) controls on temporary copies of the built segments
#   --selftest        controls on a synthetic table with a fake curl first on PATH
set -eu

ROOT=$(CDPATH= cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"

PIN=98154dafd5ac50e74ee09a5de1035d24a53f54f0
MIRROR_PIN=e356bf3f56f7afbf7e5246329562f145965cfdfc
PRIMARY_BASE=https://raw.githubusercontent.com/n64brew/libdragon/$PIN
MIRROR_BASE=https://raw.githubusercontent.com/DragonMinded/libdragon/$MIRROR_PIN
UCODE_DIR=build/fixtures/ucode
MANIFEST=fixtures/manifest.json

die()
{
    printf 'error: %s\n' "$*" >&2
    exit 1
}

# path size sha256 (digests recorded independently by the fan-out corpus lens from the pinned commit)
prod_table()
{
    cat <<'EOF'
include/rsp.inc 49202 486640e47580369f8db4175fa6bcc04baef0ff23387bfa1fb6c2c5dd8c77f5ff
include/rsp_queue.inc 31978 68be661007f579f104b39d20e72af7d03f0ca39f9f57646e15ff48048fa815fd
include/rsp_dma.inc 6208 846ffc931a5e6573d57d7e38598d9319e7902096a467c19d17243bad0f229a47
include/rsp_assert.inc 525 ff315b8dbcb5690a79cc538824f21005fac7434ddc857563b89fdf69bd507070
include/rspq_constants.h 5142 8230892aa2a64c53e965d154d0f0b4a7ab4a213ac6e9ab3baf1e098ecc92de20
include/rdpq_constants.h 1500 0ce89e235a5ed8c92999e68ef041fa10e7c4ea095dd31885224dd3b45b3a3e8e
rsp.ld 1749 fb330e6819dd6cfd67f5272b0715bc8be317f44a88c55c583bbf9c3a4805f411
src/rspq/rsp_queue.S 519 f0c12632a295e66d9d5670c7ba50f30525abb2bb016a00deaaf285b11c4354b7
src/audio/rsp_mixer.S 42484 4d9cd2e324a3d0ed461ee3d2880071a125058d2e24841af9ec9220b060ca9cd6
src/rdpq/rsp_rdpq.S 29925 cd9fd0f52d76f2c8c752d7ace56f6153ec887e992138fcf03b0e8e36affc7693
include/rsp_rdpq.inc 45060 5e1d6bd1e57701b5bb89c8923c8146c5ca20eaabbd3764feabd02f5993b5ef19
include/rsp_rdpq_tri.inc 32807 e1e17fd686a1e2800b0a7eaafe1c43a309a86705e54afa869de86a257b351716
include/rdpq_macros.h 43781 6c1ee24daa618cdca631dbc57bcb32f982a6c2c30bfa42f5d03ba81355c57cc5
LICENSE.md 1210 88d9b4eb60579c191ec391ca04c16130572d7eedc4a86daa58bf28c6e14c9bcd
EOF
}

sha256_stream()
{
    if command -v shasum >/dev/null 2>&1; then
        shasum -a 256 | awk '{print $1}'
    elif command -v sha256sum >/dev/null 2>&1; then
        sha256sum | awk '{print $1}'
    else
        die 'shasum or sha256sum is required'
    fi
}

sha256_file()
{
    sha256_stream < "$1"
}

sha256_many0()
{
    if command -v shasum >/dev/null 2>&1; then
        xargs -0 shasum -a 256 2>/dev/null
    else
        xargs -0 sha256sum 2>/dev/null
    fi
}

# Whole-set verification: verify_set TABLE DIR (read-only; dies with its own message per deviation).
verify_set()
{
    vs_table=$1
    vs_dir=$2
    [ ! -L "$vs_dir" ] || die "symlink at the source directory root"
    [ -d "$vs_dir" ] || die "missing file set: source directory is absent"
    while read -r vs_p vs_size vs_hash; do
        vs_f=$vs_dir/$vs_p
        if [ -L "$vs_f" ]; then
            die "symlink in place of $vs_p"
        fi
        [ -e "$vs_f" ] || die "missing file: $vs_p"
        [ -f "$vs_f" ] || die "not a regular file: $vs_p"
        vs_have=$(wc -c < "$vs_f" | tr -d ' ')
        if [ "$vs_have" -lt "$vs_size" ]; then
            die "short file: $vs_p has $vs_have bytes, expected $vs_size"
        elif [ "$vs_have" -gt "$vs_size" ]; then
            die "long file: $vs_p has $vs_have bytes, expected $vs_size"
        fi
        [ "$(sha256_file "$vs_f")" = "$vs_hash" ] || die "hash mismatch: $vs_p has the right size and the wrong sha256"
    done < "$vs_table"
    vs_list=$(find "$vs_dir" -mindepth 1 | sort)
    while IFS= read -r vs_e; do
        [ -n "$vs_e" ] || continue
        vs_rel=${vs_e#"$vs_dir"/}
        if [ -L "$vs_e" ]; then
            die "symlink in the set: $vs_rel"
        elif [ -d "$vs_e" ]; then
            awk -v r="$vs_rel/" 'index($1, r) == 1 { f = 1 } END { exit !f }' "$vs_table" || \
                die "extra nested entry: directory $vs_rel is not part of the listed set"
        elif [ -f "$vs_e" ]; then
            awk -v r="$vs_rel" '$1 == r { f = 1 } END { exit !f }' "$vs_table" || {
                case $vs_rel in
                    */*) die "extra nested entry: file $vs_rel is not listed" ;;
                    *) die "extra file: $vs_rel is not listed" ;;
                esac
            }
        else
            die "unsupported entry type: $vs_rel"
        fi
    done <<EOF
$vs_list
EOF
}

sanitized_tail()
{
    [ -s "$1" ] || return 0
    tail -n 2 "$1" | sed -e 's#https*://[^ ]*#<url>#g' -e 's#/[A-Za-z0-9._/-]*#<path>#g' >&2
}

# One file: the first URL, then the second only after a transport (non-zero curl) failure.
fetch_one()
{
    fo_out=$1
    fo_path=$2
    fo_pbase=$3
    fo_mbase=$4
    fo_log=$5
    for fo_base in "$fo_pbase" "$fo_mbase"; do
        [ -n "$fo_base" ] || continue
        rm -f "$fo_out"
        if curl --fail --location --silent --show-error --proto '=https' --proto-redir '=https' \
            --tlsv1.2 --connect-timeout 10 --max-time 60 --max-filesize 1048576 \
            --output "$fo_out" "$fo_base/$fo_path" </dev/null 2>>"$fo_log"; then
            return 0
        fi
        printf 'transport failure for one listed file\n' >> "$fo_log"
    done
    rm -f "$fo_out"
    sanitized_tail "$fo_log"
    die "no network or both sources failed for $fo_path: absent files are a hard failure, never a skip"
}

# fetch_set TABLE ROOT PRIMARY_BASE MIRROR_BASE : ROOT/src is the destination.
fetch_set()
{
    fs_table=$1
    fs_root=$2
    fs_pbase=$3
    fs_mbase=$4
    fs_src=$fs_root/src
    if [ -e "$fs_src" ] || [ -L "$fs_src" ]; then
        ( verify_set "$fs_table" "$fs_src" ) || \
            die "existing destination is not the listed set: refusing to repair; remove it by hand"
        printf 'ucode: existing source set verified\n'
        return 0
    fi
    fs_parent=$(dirname "$fs_root")
    mkdir -p "$fs_parent"
    fs_stage=$(mktemp -d "$fs_parent/stage.XXXXXX")
    fs_log=$fs_parent/fetch.log
    : > "$fs_log"
    trap 'rm -rf "$fs_stage"; [ -z "$TABLE_FILE" ] || rm -f "$TABLE_FILE"' EXIT
    trap 'rm -rf "$fs_stage"; exit 1' HUP INT TERM
    while read -r fs_p fs_size fs_hash; do
        mkdir -p "$fs_stage/src/$(dirname "$fs_p")"
        fetch_one "$fs_stage/src/$fs_p" "$fs_p" "$fs_pbase" "$fs_mbase" "$fs_log"
    done < "$fs_table"
    verify_set "$fs_table" "$fs_stage/src"
    mkdir -p "$fs_root"
    mv "$fs_stage/src" "$fs_src"
    rm -rf "$fs_stage"
    trap 'rm -f "$TABLE_FILE"' EXIT
    trap - HUP INT TERM
    printf 'ucode: fetched and verified %s files\n' "$(wc -l < "$fs_table" | tr -d ' ')"
}

# Expected manifest lines derived from the table: id path revision sha256 size (tab separated).
table_rows()
{
    jq -Rr --arg pin "$2" '
        split(" ") |
        ["ucode-src-" + (.[0] | split("/") | last | ascii_downcase | gsub("[._]"; "-")),
         .[0], $pin, .[2], .[1]] | @tsv' < "$1"
}

manifest_rows()
{
    jq -r '.entries[] | select(.id | startswith("ucode-src-")) |
        [.id, .source.path, .source.revision, .sha256, (.size | tostring)] | @tsv' "$1"
}

check_manifest()
{
    cm_table=$1
    cm_manifest=$2
    cm_pin=$3
    command -v jq >/dev/null 2>&1 || die 'jq is required'
    cm_a=$(mktemp "${TMPDIR:-/tmp}/ucode-a.XXXXXX")
    cm_b=$(mktemp "${TMPDIR:-/tmp}/ucode-b.XXXXXX")
    table_rows "$cm_table" "$cm_pin" | sort > "$cm_a"
    manifest_rows "$cm_manifest" | sort > "$cm_b"
    cut -f1 "$cm_a" | sort > "$cm_a.ids"
    cut -f1 "$cm_b" | sort > "$cm_b.ids"
    cm_removed=$(comm -23 "$cm_a.ids" "$cm_b.ids")
    cm_added=$(comm -13 "$cm_a.ids" "$cm_b.ids")
    cm_diff=$(comm -3 "$cm_a" "$cm_b" | cut -f1-2 | sort -u)
    rm -f "$cm_a" "$cm_b" "$cm_a.ids" "$cm_b.ids"
    [ -z "$cm_removed" ] || die "manifest row removed: builder list entry has no ucode-src row: $(printf '%s' "$cm_removed" | tr '\n' ' ')"
    [ -z "$cm_added" ] || die "manifest row added: ucode-src row is not in the builder list: $(printf '%s' "$cm_added" | tr '\n' ' ')"
    [ -z "$cm_diff" ] || die "manifest row differs from the builder list (path, revision, digest or size)"
    printf 'ucode: manifest rows equal the builder list (%s)\n' "$(wc -l < "$cm_table" | tr -d ' ')"
}

# check_tracked_files TABLE : NUL-separated tracked paths on stdin.
check_tracked_files()
{
    ct_hits=$(sha256_many0 | awk 'NR == FNR { d[$3] = 1; next } ($1 in d) { print $2 }' "$1" - || true)
    [ -z "$ct_hits" ] || die "tracked file has the sha256 of a corpus digest: $(printf '%s' "$ct_hits" | tr '\n' ' ')"
}

check_tracked()
{
    ctk_t=$(mktemp "${TMPDIR:-/tmp}/ucode-trk.XXXXXX")
    { cat "$1"; segment_digest_lines; } > "$ctk_t"
    git ls-files -z | check_tracked_files "$ctk_t" || { rm -f "$ctk_t"; exit 1; }
    rm -f "$ctk_t"
    printf 'ucode: no tracked file has a corpus or segment digest\n'
}

# ---------------------------------------------------------------- compile recipe

TOOL_DIR=build/tools/install/bin
TOOL_STAMP=build/tools/qualified-host-tools.json
AS=${T64_MIPS_AS:-$TOOL_DIR/mips64-elf-as}
LD=${T64_MIPS_LD:-$TOOL_DIR/mips64-elf-ld}
OBJCOPY=${T64_MIPS_OBJCOPY:-$TOOL_DIR/mips64-elf-objcopy}
BINUTILS_SHA256=c50c0e7f9cb188980e2cc97e4537626b1672441815587f1eab69d2a1bfbef5d2
AUTHORED_INC=fixtures/ucode/include

# name text-size text-sha256 data-size data-sha256 (pinned by the milestone synthesis, never edited
# without a new numbered plan; independent of any emulator output)
segment_table()
{
    cat <<'EOF'
queue 648 71f2d919a312a7c471e904ee81bb46b389b997ab6861d9593cb4aa3a3dadc4a6 512 12f20f9751b831c05b1028285a6e8778ff58dcb7b5a5decef9255ae6393d6cd5
mixer 3360 4fb6089871c52d4b37d8ff1b354bd6558004bd2e1aebef2925e3dbbc3f08b401 736 f47d70f6e0a23cf3c6cd96718c02f31c5cf1bcacfe2e455c3fb8f8e029be42fd
rdpq 3768 f0e92f2c072e2eeeb4962984b4086a0c4ddbb40e4f76485ddb69284c18beeb47 1096 1aca00835bad84316c16b552016f9e5a6e8da4ed39ff9c148c9bce79e9876c7e
EOF
}

# source path of each microcode under the fetched tree (queue mixer rdpq)
segment_source()
{
    case $1 in
        queue) printf 'src/rspq/rsp_queue.S\n' ;;
        mixer) printf 'src/audio/rsp_mixer.S\n' ;;
        rdpq) printf 'src/rdpq/rsp_rdpq.S\n' ;;
        *) die "unknown microcode $1" ;;
    esac
}

check_tools()
{
    [ -f "$TOOL_STAMP" ] || die 'qualified host tool receipt is absent'
    for ct_t in "$AS" "$LD" "$OBJCOPY"; do
        [ -x "$ct_t" ] || die "qualified host tool is unavailable: $(basename "$ct_t")"
    done
    jq -e --arg as "$(sha256_file "$AS")" --arg ld "$(sha256_file "$LD")" \
        --arg oc "$(sha256_file "$OBJCOPY")" --arg b "$BINUTILS_SHA256" \
        '.source.sha256 == $b and .tools.as.sha256 == $as and .tools.ld.sha256 == $ld and
         .tools.objcopy.sha256 == $oc' "$TOOL_STAMP" >/dev/null || \
        die 'qualified host tool hashes differ from the saved receipt'
    [ "$("$AS" --version 2>&1 | sed -n '1p')" = 'GNU assembler (GNU Binutils) 2.45' ] || die 'unexpected MIPS assembler version'
    [ "$("$LD" --version 2>&1 | sed -n '1p')" = 'GNU ld (GNU Binutils) 2.45' ] || die 'unexpected MIPS linker version'
}

# BEGIN RECIPE (the sha256 of the lines between the markers is recorded in the six segment rows)
# compile_one SRCDIR INCDIR OUTDIR NAME : preprocess, assemble, link, extract; asserts stay ON (never NDEBUG)
compile_one()
{
    co_src=$1
    co_inc=$2
    co_out=$3
    co_name=$4
    co_work=$co_out/work
    mkdir -p "$co_work"
    co_log=$co_work/$co_name.log
    : > "$co_log"
    co_in=$co_src/$(segment_source "$co_name")
    (
        unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
        cc -E -P -x assembler-with-cpp -nostdinc -undef -D__ASSEMBLER__ \
            -I "$co_inc" -I "$co_src/include" "$co_in" -o "$co_work/$co_name.s" 2>>"$co_log" &&
        "$AS" -march=mips1 -mabi=32 -EB --fatal-warnings -o "$co_work/$co_name.o" "$co_work/$co_name.s" 2>>"$co_log" &&
        "$LD" -m elf32ebmip -EB -T "$co_src/rsp.ld" --gc-sections -o "$co_work/$co_name.elf" "$co_work/$co_name.o" 2>>"$co_log" &&
        "$OBJCOPY" -O binary -j .text "$co_work/$co_name.elf" "$co_out/rsp_$co_name.text.bin" 2>>"$co_log" &&
        "$OBJCOPY" -O binary -j .data "$co_work/$co_name.elf" "$co_out/rsp_$co_name.data.bin" 2>>"$co_log"
    ) || {
        printf 'error: compile of %s failed; sanitized tool output (first error lines):\n' "$co_name" >&2
        grep -i -m2 'error' "$co_log" | sed -e "s#[^ ]*/##g" >&2 || true
        return 1
    }
}
# END RECIPE

compile_all()
{
    ca_out=$prod_root/out
    rm -rf "$ca_out"
    mkdir -p "$ca_out"
    for ca_n in queue mixer rdpq; do
        compile_one "$prod_root/src" "$ROOT/$AUTHORED_INC" "$ca_out" "$ca_n" || die "microcode $ca_n did not build"
    done
    printf 'ucode: built three microcodes (six segments)\n'
}

# qualify_segments OUTDIR : sizes and digests against the literal table
qualify_segments()
{
    qs_out=$1
    qs_bad=0
    while read -r qs_n qs_ts qs_th qs_ds qs_dh; do
        for qs_k in text data; do
            if [ "$qs_k" = text ]; then qs_s=$qs_ts; qs_h=$qs_th; else qs_s=$qs_ds; qs_h=$qs_dh; fi
            qs_f=$qs_out/rsp_$qs_n.$qs_k.bin
            if [ ! -f "$qs_f" ]; then
                printf 'ucode segment %s %s: MISSING\n' "$qs_n" "$qs_k"
                qs_bad=1
                continue
            fi
            qs_hs=$(wc -c < "$qs_f" | tr -d ' ')
            qs_hh=$(sha256_file "$qs_f")
            if [ "$qs_hs" = "$qs_s" ] && [ "$qs_hh" = "$qs_h" ]; then
                printf 'ucode segment %s %s: %s bytes ok\n' "$qs_n" "$qs_k" "$qs_hs"
            else
                printf 'ucode segment %s %s: MISMATCH (size %s want %s)\n' "$qs_n" "$qs_k" "$qs_hs" "$qs_s"
                qs_bad=1
            fi
        done
    done <<EOF
$(segment_table)
EOF
    [ "$qs_bad" -eq 0 ] || die 'segment digest or size mismatch'
}

# check_structure OUTDIR : every segment fits 4096 bytes; the mixer and rdpq overlays begin with the kernel's
# whole text and data (the linker's own memory bound for data plus bss stays enforced by the linker script).
check_structure()
{
    cs_out=$1
    for cs_n in queue mixer rdpq; do
        for cs_k in text data; do
            cs_f=$cs_out/rsp_$cs_n.$cs_k.bin
            [ -f "$cs_f" ] || die "segment missing: $cs_n $cs_k"
            cs_sz=$(wc -c < "$cs_f" | tr -d ' ')
            [ "$cs_sz" -le 4096 ] || die "segment exceeds 4096 bytes: $cs_n $cs_k has $cs_sz"
        done
    done
    for cs_k in text data; do
        cs_ker=$cs_out/rsp_queue.$cs_k.bin
        cs_kn=$(wc -c < "$cs_ker" | tr -d ' ')
        for cs_n in mixer rdpq; do
            cs_f=$cs_out/rsp_$cs_n.$cs_k.bin
            cs_sz=$(wc -c < "$cs_f" | tr -d ' ')
            [ "$cs_sz" -ge "$cs_kn" ] || die "short overlay: $cs_n $cs_k has $cs_sz bytes, shorter than the kernel $cs_kn"
            head -c "$cs_kn" "$cs_f" | cmp -s - "$cs_ker" || die "kernel $cs_k prefix differs: $cs_n does not begin with the kernel $cs_k"
        done
    done
}

# Lines "name size sha256" of the six pinned segments (same column order as the source table).
segment_digest_lines()
{
    segment_table | awk '{ printf "rsp_%s.text %s %s\nrsp_%s.data %s %s\n", $1, $2, $3, $1, $4, $5 }'
}

# sha256 of the lines strictly between the two recipe marker comments of this script.
recipe_section_hash()
{
    awk '/^# BEGIN RECIPE/ { f = 1; next } /^# END RECIPE/ { f = 0 } f' "$ROOT/scripts/build-ucode.sh" | sha256_stream
}

# qualify_rows OUTDIR MANIFEST : the six built segments against the six ucode-<name>-<kind> rows, and the
# header and recipe hashes recorded in the row recipe against the files (gov.manifest.repo cannot check
# these rows: they carry no path).
qualify_rows()
{
    qr_out=$1
    qr_man=$2
    command -v jq >/dev/null 2>&1 || die 'jq is required'
    qr_hdr=$(sha256_file "$ROOT/$AUTHORED_INC/regdef.h")
    qr_rec=$(recipe_section_hash)
    for qr_n in queue mixer rdpq; do
        for qr_k in text data; do
            qr_f=$qr_out/rsp_$qr_n.$qr_k.bin
            [ -f "$qr_f" ] || die "segment missing: $qr_n $qr_k"
            qr_want=$(jq -r --arg id "ucode-$qr_n-$qr_k" \
                '.entries[] | select(.id == $id) | "\(.sha256) \(.size)"' "$qr_man")
            [ -n "$qr_want" ] || die "manifest row is absent: ucode-$qr_n-$qr_k"
            [ "$(sha256_file "$qr_f") $(wc -c < "$qr_f" | tr -d ' ')" = "$qr_want" ] || \
                die "segment $qr_n $qr_k differs from its manifest row"
            jq -e --arg id "ucode-$qr_n-$qr_k" --arg h "regdef.h sha256 $qr_hdr" --arg r "recipe-section sha256 $qr_rec" \
                '.entries[] | select(.id == $id) | (.build.recipe | contains($h) and contains($r)) and
                 (.build.toolchain == ["GNU Binutils 2.45"]) and (has("path") | not)' "$qr_man" >/dev/null || \
                die "row ucode-$qr_n-$qr_k records a different header hash, recipe hash, toolchain or has a path"
        done
    done
    printf 'ucode: six segment rows equal the built segments (header and recipe hashes match)\n'
}

qualify()
{
    qualify_segments "$prod_root/out"
    check_structure "$prod_root/out"
    qualify_rows "$prod_root/out" "$MANIFEST"
    printf 'ucode qualify PASS\n'
}

# ---------------------------------------------------------------- selftest

st_fail=0
st_n=0

st_ok()
{
    st_n=$((st_n + 1))
    printf 'control %s: ok\n' "$1"
}

st_bad()
{
    st_n=$((st_n + 1))
    st_fail=$((st_fail + 1))
    printf 'control %s: FAIL (%s)\n' "$1" "$2"
}

expect_fail()
{
    ef_label=$1
    ef_want=$2
    shift 2
    if ( "$@" ) > "$ST/out" 2> "$ST/err"; then
        st_bad "$ef_label" "expected a failure"
    elif grep -q -- "$ef_want" "$ST/err"; then
        st_ok "$ef_label"
    else
        st_bad "$ef_label" "message lacks '$ef_want'"
    fi
}

expect_ok()
{
    eo_label=$1
    shift
    if ( "$@" ) > "$ST/out" 2> "$ST/err"; then
        st_ok "$eo_label"
    else
        st_bad "$eo_label" "expected success"
    fi
}

st_mkgood()
{
    mkdir -p "$1/a/c"
    printf 'alpha-content-1234\n' > "$1/a/x.txt"
    printf 'bravo\n' > "$1/b.txt"
    printf 'charlie-charlie\n' > "$1/a/c/y.txt"
}

st_mktable()
{
    : > "$2"
    for st_p in a/x.txt b.txt a/c/y.txt; do
        printf '%s %s %s\n' "$st_p" "$(wc -c < "$1/$st_p" | tr -d ' ')" "$(sha256_file "$1/$st_p")" >> "$2"
    done
}

# st_mkcurl DIR PRIMARY_MODE MIRROR_MODE : modes ok | bad (right size, wrong bytes) | fail (transport)
st_mkcurl()
{
    mkdir -p "$1"
    printf '%s\n' "$2" > "$1/pmode"
    printf '%s\n' "$3" > "$1/mmode"
    printf '%s\n' "$ST/ref" > "$1/src"
    : > "$1/calls"
    cat > "$1/curl" <<'EOF'
#!/bin/sh
here=$(dirname "$0")
out=
url=
while [ $# -gt 0 ]; do
    case $1 in
        --output) out=$2; shift 2 ;;
        --connect-timeout|--max-time|--max-filesize|--proto|--proto-redir) shift 2 ;;
        -*) shift ;;
        *) url=$1; shift ;;
    esac
done
case $url in
    */primary/*) w=primary; mode=$(cat "$here/pmode") ;;
    */mirror/*) w=mirror; mode=$(cat "$here/mmode") ;;
    *) exit 2 ;;
esac
echo "$w" >> "$here/calls"
rel=${url#*/$w/}
src=$(cat "$here/src")
case $mode in
    ok) cp "$src/$rel" "$out" ;;
    bad) { printf 'X'; tail -c +2 "$src/$rel"; } > "$out" ;;
    fail) exit 6 ;;
esac
EOF
    chmod +x "$1/curl"
}

st_fetch()
{
    # st_fetch FAKEDIR ROOT
    ( PATH="$1:$PATH"; fetch_set "$ST/table" "$2" https://example.invalid/primary https://example.invalid/mirror )
}

selftest()
{
    command -v jq >/dev/null 2>&1 || die 'jq is required'
    rm -f "$TABLE_FILE"
    TABLE_FILE=
    mkdir -p "$UCODE_DIR"
    ST=$ROOT/$(mktemp -d "$UCODE_DIR/selftest.XXXXXX")
    trap 'rm -rf "$ST"' EXIT
    trap 'rm -rf "$ST"; exit 1' HUP INT TERM
    st_mkgood "$ST/ref"
    st_mktable "$ST/ref" "$ST/table"

    expect_ok 'good-set-accepted' verify_set "$ST/table" "$ST/ref"

    cp -R "$ST/ref" "$ST/w1"; printf 'omega-content-1234\n' > "$ST/w1/a/x.txt"
    expect_fail 'wrong-hash-equal-size' 'hash mismatch' verify_set "$ST/table" "$ST/w1"
    cp -R "$ST/ref" "$ST/w2"; printf 'alpha\n' > "$ST/w2/a/x.txt"
    expect_fail 'short-file' 'short file' verify_set "$ST/table" "$ST/w2"
    cp -R "$ST/ref" "$ST/w3"; printf 'alpha-content-1234-and-more\n' > "$ST/w3/a/x.txt"
    expect_fail 'long-file' 'long file' verify_set "$ST/table" "$ST/w3"
    cp -R "$ST/ref" "$ST/w4"; rm "$ST/w4/b.txt"
    expect_fail 'missing-file' 'missing file' verify_set "$ST/table" "$ST/w4"
    cp -R "$ST/ref" "$ST/w5"; printf 'z\n' > "$ST/w5/extra.txt"
    expect_fail 'extra-file' 'extra file' verify_set "$ST/table" "$ST/w5"
    cp -R "$ST/ref" "$ST/w6"; mkdir -p "$ST/w6/a/c/z"; printf 'z\n' > "$ST/w6/a/c/z/w.txt"
    expect_fail 'extra-nested-entry' 'extra nested entry' verify_set "$ST/table" "$ST/w6"
    cp -R "$ST/ref" "$ST/w7"; rm "$ST/w7/b.txt"; ln -s a/x.txt "$ST/w7/b.txt"
    expect_fail 'symlink' 'symlink' verify_set "$ST/table" "$ST/w7"

    jq -Rn --arg pin "$PIN" '[inputs | split(" ") | {
        id: ("ucode-src-" + (.[0] | split("/") | last | ascii_downcase | gsub("[._]"; "-"))),
        source: {path: .[0], revision: $pin}, sha256: .[2], size: (.[1] | tonumber)}] | {entries: .}' \
        < "$ST/table" > "$ST/m-good.json"
    expect_ok 'manifest-equal' check_manifest "$ST/table" "$ST/m-good.json" "$PIN"
    jq 'del(.entries[0])' "$ST/m-good.json" > "$ST/m-removed.json"
    expect_fail 'manifest-row-removed' 'manifest row removed' check_manifest "$ST/table" "$ST/m-removed.json" "$PIN"
    jq '.entries += [{id: "ucode-src-extra-x", source: {path: "extra.x", revision: "'"$PIN"'"}, sha256: "00", size: 1}]' \
        "$ST/m-good.json" > "$ST/m-added.json"
    expect_fail 'manifest-row-added' 'manifest row added' check_manifest "$ST/table" "$ST/m-added.json" "$PIN"
    jq '.entries[0].sha256 = "00"' "$ST/m-good.json" > "$ST/m-diff.json"
    expect_fail 'manifest-row-digest-differs' 'manifest row differs' check_manifest "$ST/table" "$ST/m-diff.json" "$PIN"

    mkdir -p "$ST/tr"; printf 'unrelated\n' > "$ST/tr/clean.txt"; cp "$ST/ref/a/x.txt" "$ST/tr/copy.txt"
    expect_ok 'tracked-clean' sh -c 'printf "%s\0" "$1/clean.txt" | "$2" --check-tracked-stdin "$3"' _ "$ST/tr" "$ROOT/scripts/build-ucode.sh" "$ST/table"
    expect_fail 'tracked-corpus-digest' 'corpus digest' sh -c 'printf "%s\0" "$1/clean.txt" "$1/copy.txt" | "$2" --check-tracked-stdin "$3"' _ "$ST/tr" "$ROOT/scripts/build-ucode.sh" "$ST/table"

    st_mkcurl "$ST/f1" ok ok
    expect_ok 'fetch-primary-ok' st_fetch "$ST/f1" "$ST/r1/pin"
    if [ -d "$ST/r1/pin/src" ] && ! grep -q mirror "$ST/f1/calls"; then st_ok 'fetch-primary-ok-no-mirror-call'; else st_bad 'fetch-primary-ok-no-mirror-call' 'destination or calls wrong'; fi

    st_mkcurl "$ST/f2" bad ok
    expect_fail 'primary-wrong-bytes-no-mirror' 'hash mismatch' st_fetch "$ST/f2" "$ST/r2/pin"
    if ! grep -q mirror "$ST/f2/calls" && [ -s "$ST/f2/calls" ] && [ ! -e "$ST/r2/pin/src" ]; then st_ok 'primary-wrong-bytes-mirror-untouched'; else st_bad 'primary-wrong-bytes-mirror-untouched' 'mirror was tried or destination written'; fi
    if [ -z "$(find "$ST/r2" -name 'stage.*' 2>/dev/null)" ]; then st_ok 'primary-wrong-bytes-stage-cleaned'; else st_bad 'primary-wrong-bytes-stage-cleaned' 'staging directory left behind'; fi

    st_mkcurl "$ST/f3" fail ok
    expect_ok 'primary-transport-failure-mirror-right-bytes' st_fetch "$ST/f3" "$ST/r3/pin"
    if grep -q mirror "$ST/f3/calls" && [ -d "$ST/r3/pin/src" ]; then st_ok 'mirror-was-used-after-transport-failure'; else st_bad 'mirror-was-used-after-transport-failure' 'mirror not used'; fi

    st_mkcurl "$ST/f4" fail bad
    expect_fail 'primary-transport-failure-mirror-wrong-bytes' 'hash mismatch' st_fetch "$ST/f4" "$ST/r4/pin"
    if [ ! -e "$ST/r4/pin/src" ]; then st_ok 'mirror-wrong-bytes-destination-absent'; else st_bad 'mirror-wrong-bytes-destination-absent' 'destination written'; fi

    st_mkcurl "$ST/f5" fail fail
    expect_fail 'both-urls-failing-destination-absent' 'no network' st_fetch "$ST/f5" "$ST/r5/pin"
    if [ ! -e "$ST/r5/pin/src" ]; then st_ok 'both-failing-destination-absent'; else st_bad 'both-failing-destination-absent' 'destination written'; fi

    st_mkcurl "$ST/f6" ok ok
    mkdir -p "$ST/r6/pin"; cp -R "$ST/w1" "$ST/r6/pin/src"
    st_before=$(sha256_file "$ST/r6/pin/src/a/x.txt")
    expect_fail 'bad-existing-destination-refused' 'refusing to repair' st_fetch "$ST/f6" "$ST/r6/pin"
    if [ "$(sha256_file "$ST/r6/pin/src/a/x.txt")" = "$st_before" ] && [ ! -s "$ST/f6/calls" ]; then st_ok 'bad-existing-destination-never-repaired'; else st_bad 'bad-existing-destination-never-repaired' 'destination changed or network used'; fi

    st_mkcurl "$ST/f7" fail fail
    mkdir -p "$ST/r7/pin"; cp -R "$ST/ref" "$ST/r7/pin/src"
    expect_ok 'good-existing-destination-no-network' st_fetch "$ST/f7" "$ST/r7/pin"

    if [ "$(prod_table | wc -l | tr -d ' ')" -eq 14 ] && \
        [ "$(prod_table | awk '{s += $2} END {print s}')" -eq 292090 ]; then
        st_ok 'production-table-14-files-292090-bytes'
    else
        st_bad 'production-table-14-files-292090-bytes' 'count or byte total differs'
    fi

    if [ "$st_fail" -ne 0 ]; then
        printf 'ucode selftest FAIL (%s of %s controls)\n' "$st_fail" "$st_n" >&2
        exit 1
    fi
    printf 'ucode selftest PASS (%s controls)\n' "$st_n"
}

# probe_check HEADERDIR WORKDIR : assemble the o32 register probe with the given header directory and the
# microcode's own flags, then compare each stored word with the hand-written literal words by name.
PROBE_NAMES='zero AT v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp s8 ra fp'
probe_check()
{
    pk_hdr=$1
    pk_w=$2
    mkdir -p "$pk_w"
    check_tools
    (
        unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
        cc -E -P -x assembler-with-cpp -nostdinc -undef -D__ASSEMBLER__ -I "$pk_hdr" \
            "$ROOT/fixtures/ucode/regcheck.S" -o "$pk_w/regcheck.s" 2>"$pk_w/regcheck.log" &&
        "$AS" -march=mips1 -mabi=32 -EB --fatal-warnings -o "$pk_w/regcheck.o" "$pk_w/regcheck.s" 2>>"$pk_w/regcheck.log" &&
        "$OBJCOPY" -O binary -j .text "$pk_w/regcheck.o" "$pk_w/regcheck.bin" 2>>"$pk_w/regcheck.log"
    ) || {
        grep -i -m2 'error' "$pk_w/regcheck.log" | sed -e "s#[^ ]*/##g" >&2 || true
        die 'probe did not assemble'
    }
    pk_hex=$(od -An -v -tx1 "$pk_w/regcheck.bin" | tr -d ' \n' | tr 'a-f' 'A-F')
    pk_i=0
    for pk_n in $PROBE_NAMES; do
        pk_want=$(awk -v n="$pk_n" '/^#/ { next } { for (i = 2; i <= NF; i++) if ($i == n) { print substr($1, 3); exit } }' \
            "$ROOT/fixtures/ucode/regcheck.expected")
        [ -n "$pk_want" ] || die "probe expectation is absent for $pk_n"
        pk_have=$(printf '%s' "$pk_hex" | cut -c "$((pk_i * 8 + 1))-$((pk_i * 8 + 8))")
        [ "$pk_have" = "$pk_want" ] || die "probe word $pk_i ($pk_n) is 0x$pk_have, expected 0x$pk_want: the header is not o32"
        pk_i=$((pk_i + 1))
    done
    [ "${#pk_hex}" -eq $((pk_i * 8)) ] || die "probe has $((${#pk_hex} / 8)) words, expected $pk_i"
}

# flip_byte FILE OFFSET : add one to the byte at OFFSET (modulo 256)
flip_byte()
{
    fb_b=$(dd if="$1" bs=1 skip="$2" count=1 2>/dev/null | od -An -tu1 | tr -d ' ')
    fb_n=$(( (fb_b + 1) % 256 ))
    printf "\\$(printf '%03o' "$fb_n")" | dd of="$1" bs=1 seek="$2" conv=notrunc 2>/dev/null
}

# Controls run on temporary copies of the built segments and never touch the verified output directory.
selftest_build()
{
    [ -f "$prod_root/out/rsp_queue.text.bin" ] || die 'built segments are absent: run --build first'
    mkdir -p "$UCODE_DIR"
    ST=$ROOT/$(mktemp -d "$UCODE_DIR/build.ctl.XXXXXX")
    trap 'rm -rf "$ST"' EXIT
    trap 'rm -rf "$ST"; exit 1' HUP INT TERM
    cp -R "$prod_root/out" "$ST/ref"
    rm -rf "$ST/ref/work"

    expect_ok 'clean-copy-passes' check_structure "$ST/ref"

    cp -R "$ST/ref" "$ST/c1"
    dd if=/dev/zero bs=1 count=737 >> "$ST/c1/rsp_mixer.text.bin" 2>/dev/null
    expect_fail 'segment-4097-bytes' 'exceeds 4096 bytes' check_structure "$ST/c1"

    cp -R "$ST/ref" "$ST/c2"
    flip_byte "$ST/c2/rsp_mixer.text.bin" 0
    expect_fail 'flipped-prefix-byte' 'kernel text prefix differs' check_structure "$ST/c2"

    cp -R "$ST/ref" "$ST/c3"
    head -c 647 "$ST/ref/rsp_mixer.text.bin" > "$ST/c3/rsp_mixer.text.bin"
    expect_fail 'short-overlay' 'short overlay' check_structure "$ST/c3"

    cp -R "$ST/ref" "$ST/c4"
    flip_byte "$ST/c4/rsp_rdpq.data.bin" 511
    expect_fail 'flipped-last-data-prefix-byte' 'kernel data prefix differs' check_structure "$ST/c4"

    selftest_build_extra

    if [ "$st_fail" -ne 0 ]; then
        printf 'ucode build controls FAIL (%s of %s controls)\n' "$st_fail" "$st_n" >&2
        exit 1
    fi
    printf 'ucode build controls PASS (%s controls)\n' "$st_n"
}

# Register-probe controls: the authored o32 header is accepted; a wrong header and a seeded n32 header are
# refused by the probe; the n32 header still builds the queue kernel silently with the same data digest,
# which is why both the probe and the pinned text digests exist.
selftest_build_extra()
{
    expect_ok 'probe-authored-o32-header-accepted' probe_check "$AUTHORED_INC" "$ST/p0"

    mkdir -p "$ST/hw"
    sed 's/^#define ra \$31/#define ra $30/' "$AUTHORED_INC/regdef.h" > "$ST/hw/regdef.h"
    expect_fail 'probe-wrong-header-refused' 'probe word 31 (ra)' probe_check "$ST/hw" "$ST/p1"

    mkdir -p "$ST/n32"
    sed -e 's/^#define t0 \$8$/#define t0 $12/' -e 's/^#define t1 \$9$/#define t1 $13/' \
        -e 's/^#define t2 \$10$/#define t2 $14/' -e 's/^#define t3 \$11$/#define t3 $15/' \
        "$AUTHORED_INC/regdef.h" > "$ST/n32/regdef.h"
    printf '#define a4 $8\n#define a5 $9\n#define a6 $10\n#define a7 $11\n' >> "$ST/n32/regdef.h"
    expect_fail 'probe-n32-header-refused' 'probe word 8 (t0)' probe_check "$ST/n32" "$ST/p2"

    if compile_one "$prod_root/src" "$ST/n32" "$ST/q32" queue > "$ST/out" 2> "$ST/err" &&
        [ "$(sha256_file "$ST/q32/rsp_queue.data.bin")" = "$(sha256_file "$prod_root/out/rsp_queue.data.bin")" ] &&
        [ "$(sha256_file "$ST/q32/rsp_queue.text.bin")" != "$(sha256_file "$prod_root/out/rsp_queue.text.bin")" ]; then
        st_ok 'n32-header-builds-queue-silently-data-equal-text-differs'
    else
        st_bad 'n32-header-builds-queue-silently-data-equal-text-differs' 'n32 kernel build failed or the digests do not show the expected split'
    fi
}

# ---------------------------------------------------------------- dispatch

prod_root=$UCODE_DIR/$PIN
TABLE_FILE=$(mktemp "${TMPDIR:-/tmp}/ucode-table.XXXXXX")
trap 'rm -f "$TABLE_FILE"' EXIT
prod_table > "$TABLE_FILE"

[ "$#" -gt 0 ] || die 'usage: build-ucode.sh --fetch|--verify|--check-manifest|--check-tracked|--build|--qualify|--selftest|--selftest-build'
while [ "$#" -gt 0 ]; do
    case $1 in
        --fetch)
            command -v curl >/dev/null 2>&1 || die 'curl is required'
            fetch_set "$TABLE_FILE" "$prod_root" "$PRIMARY_BASE" "$MIRROR_BASE"
            ;;
        --verify)
            verify_set "$TABLE_FILE" "$prod_root/src"
            printf 'ucode: source set verified\n'
            ;;
        --check-manifest) check_manifest "$TABLE_FILE" "$MANIFEST" "$PIN" ;;
        --check-tracked) check_tracked "$TABLE_FILE" ;;
        --check-tracked-stdin)
            # test hook: tracked paths on stdin against an explicit table file
            shift
            check_tracked_files "$1"
            ;;
        --build)
            command -v curl >/dev/null 2>&1 || die 'curl is required'
            fetch_set "$TABLE_FILE" "$prod_root" "$PRIMARY_BASE" "$MIRROR_BASE"
            verify_set "$TABLE_FILE" "$prod_root/src"
            check_tools
            compile_all
            check_structure "$prod_root/out"
            printf 'ucode source set verified at pin %s (14 files, 292090 bytes)\n' "$PIN" > "$prod_root/.verified"
            printf 'ucode: source set verified, stamp written\n'
            ;;
        --qualify) qualify ;;
        --selftest) selftest; exit 0 ;;
        --selftest-build) selftest_build; exit 0 ;;
        --probe-check)
            # test hook: probe against an explicit header directory
            probe_check "$2" "$3"
            printf 'ucode: register probe words equal the expected words\n'
            exit 0
            ;;
        *) die "unknown mode: $1" ;;
    esac
    shift
done
