#!/bin/sh
# Fail closed when the registered CTest set drifts from the reviewed inventory.
set -eu
LC_ALL=C
export LC_ALL
set -f

BASELINE_CORE='unit.common
unit.json-seeds
unit.json
unit.json-fuzz
gov.claims.selftest
gov.claims.repo
gov.claims.seeds
unit.schema-sanitize
gov.manifest.seeds
gov.manifest.schema-seeds
gov.manifest.repo
gov.manifest.require-fixtures
gov.provenance.repo
gov.provenance.selftest
repo.docs
repo.docs-selftest
repo.ci-yml
repo.ci-yml-selftest
repo.spike-decision-selftest
gov.rights.selftest
gov.rights.repo
gov.pii.selftest
gov.pii.repo
unit.classify
unit.result-goldens
unit.result-seeds
unit.suite-seeds'

BASELINE_CONTROLS='controls.positive
controls.empty-halt
controls.spin
controls.abort
controls.segv
controls.exit0-no-result
controls.exit-nonzero
controls.hang
controls.log-flood-backstop
controls.deleted-fixture
controls.tampered-digest
controls.wrong-counts
controls.fail-reported
controls.fail-after-done
controls.truncated-verdict
controls.log-invalid-utf8
controls.log-over-limit
controls.empty-bound
controls.positive-unhandled
controls.suite
controls.suite-dropped
controls.suite-truncated
controls.inventory-drift
controls.inventory
controls.hostile.baseline
controls.hostile.fifo-report
controls.hostile.fifo-capture
controls.hostile.symlink-report
controls.hostile.short-capture
controls.hostile.missing-capture
controls.hostile.orphan
controls.hostile.wall-ms-max
controls.hostile.result-tmp-fifo
controls.hostile.seal-tmp-symlink'

PHASE02_TESTS='unit.core.tracer
unit.core.profile
unit.core.lifecycle
unit.core.rom-admission
unit.core.scheduler
unit.core.digest-trace
unit.core.bus
unit.core.pi-dma
unit.core.sp-dma
unit.core.profile-result
unit.core.determinism
unit.model-result'

PHASE03_TESTS='unit.core.boot-entry
unit.core.cpu-path
unit.core.cp0-cache
unit.core.warm-device-policy
unit.core.isviewer
runner.fixture-descriptor
runner.result-v2
integration.open-ipl3-hello
controls.real.source-replaced
controls.real.open-ipl3-source-replaced
controls.real.input-partition
controls.real.empty-halt
controls.real.empty-bound
controls.real.wrong-transcript
controls.real.unsupported-opcode
controls.real.output-overflow
controls.real.identity-mismatch
integration.open-ipl3-determinism'

PHASE04_TESTS='runner.cpu-diagnostic-protocol
runner.cpu-diagnostic-inventory
runner.cpu-diagnostic
unit.core.cpu-exceptions
unit.core.cpu-mmu
unit.core.cpu-memory
unit.core.cpu-integer
unit.core.cpu-control
unit.core.cop1-state
unit.core.cop1-arithmetic
unit.core.cop1-exceptions
unit.core.cpu-cp0
unit.core.cpu-time
unit.core.cpu-link
unit.core.cpu-icache
unit.core.cpu-cache-ops
unit.core.cpu-dcache
unit.core.softfloat32
unit.core.softfloat64
unit.core.softfloat-isolation'

PHASE05_TESTS='unit.core.rsp-tracer
unit.core.rsp-control
unit.core.rsp-scalar
unit.core.rsp-transfers
unit.core.rsp-vector
unit.core.rsp-multiply
unit.core.rsp-compare
unit.core.rsp-divider
unit.core.rsp-fuzz
unit.rsp-diag-protocol
harness.rsp-qualification
harness.rsp-build
harness.rsp-run
harness.rsp-divider-audit
repo.rsp-no-hle
integration.rsp-rom-smoke'

PHASE06_TESTS='runner.cold-boot-controls
integration.cold-startup
integration.cold-hello
integration.cold-determinism
unit.core.rdram-protocol
runner.base-diagnostic-protocol
harness.base-classification
harness.base-qualification
harness.base-image
harness.base-lanes
harness.base-run
harness.base-evidence
harness.rsp-evidence-ownership'

PHASE07_TESTS='unit.core.rdp.fill
unit.core.vi.fill
unit.core.vi.timing
unit.core.vi.filters
unit.core.vi.output
unit.core.dp.transport
unit.core.rdp.copy
unit.core.rdp.triangles
unit.core.rdp.triangle-coordinates
unit.core.rdp.shared-edge
unit.core.rdp.blend-edge-overflow
unit.core.rdp.texrect-scale
unit.core.rdp.retail-wrap-triangle
unit.core.rdp.texture
unit.core.rdp.retail-gameplay
unit.core.rdp.combiner
unit.core.rdp.retail-title
unit.core.rdp.blender
unit.core.rdp.depth
runner.rdp-fill
controls.real.rdp-wrong-pixel
controls.real.rdp-replacement-fixture
controls.real.rdp-drain-cadence
harness.rdp-vi-qualification
harness.rdp-oracle-authority'

PHASE08_TESTS='unit.core.ai.tracer
unit.core.ai.profile
unit.core.ai.profile-pins
unit.core.ai.profile-mutations
unit.core.ai.old-profile-refusals
unit.core.ai.registers
unit.core.ai.cadence
unit.core.ai.output
unit.core.ai.determinism
runner.audio-pcm
runner.raw-capture
controls.real.audio-wrong-sample
controls.real.audio-drain-cadence
controls.real.raw-capture-caps
controls.real.raw-capture-errors
controls.real.raw-capture-incomplete
controls.real.raw-capture-interrupted
controls.real.raw-capture-io-errors
controls.real.raw-capture-race
controls.real.raw-capture-target-errors
harness.audio-qualification'

PHASE09_TESTS='unit.core.profile.predicate-matrix
unit.core.profile.v12-identity
unit.core.profile.quantum-identity
unit.core.profile.family-devices
unit.core.digest.sink-legacy-identity
unit.core.digest.v25-reference
unit.core.digest.v25-strip-differential
unit.core.sched.ledger
unit.core.sched.characterize-fifo
unit.core.sched.matrix
repo.si-membership-sites
repo.sched-k5-anchors
runner.guest-tick-cap
runner.fixture-transcript-pin
runner.supervisor-argv-bound
runner.phase09-tracer
runner.phase09-admit
controls.real.phase09-admit-wrong-transcript
runner.profile-table-id-length
runner.artifact-publisher
controls.artifact-substitution
harness.fsize-artifact-real-fault
harness.fsize-report-capture-still-bounded
harness.phase09-qualification
harness.phase09-stub-fails-closed
harness.upload-allowlist-artifacts
unit.core.si.atomic-queue-full
unit.core.cpu.si-store-budget
unit.core.si.device
runner.pad-poll
unit.core.joybus.parser
unit.core.input.latch-partition
controls.real.pad-wrong-value
unit.core.save.device
runner.save-fixtures
controls.real.save-wrong-byte
unit.core.save.import-export
runner.save-roundtrip
harness.phase09-collect-real
unit.replay.suite
runner.replay-mix
unit.core.state.export
runner.state-export
unit.core.state.import
harness.state-field-use-audit'

# Phase 10 names (carry-in closure before the freeze): every name also carries
# the extra CTest label phase10, which sh scripts/preflight-phase10.sh compares
# with this block.
PHASE10_TESTS='repo.p10-mutant-anchors
unit.core.k1.dispatch-refusal
unit.core.k1.apply-refusal
unit.core.profile.v26-identity
unit.core.profile.v26-isviewer
unit.core.profile.v26-predicate-matrix
unit.core.digest.v26-completeness
unit.core.digest.v26-strip-differential
unit.core.rdp.depth-composite-accepted
unit.core.rdp.depth-composite-wrong-depth
unit.core.rdp.depth-composite-sidecar
unit.core.state.export-v26
unit.core.state.export-v26-bounds
unit.core.state.import-v26-roundtrip
unit.core.state.import-v26-hostile
unit.core.vg.decal-equality
unit.core.vg.primitive-z-saturation
unit.core.vg.delta-ceiling
unit.core.vg.z-exponent-boundaries
unit.core.vg.ntsc-clock
unit.core.vg.rgba5551-alpha-clear
unit.core.vg.serrate-filter-parity
unit.core.vg.perspective-floor
unit.core.vg.shade-floor-bayer
runner.composite-two-run
harness.composite-oracle
controls.real.composite-wrong-rom
runner.state-format-v26
runner.composite-state-v2
harness.phase10-qualification'

# Phase 11 names (installed consumer and freeze candidate): every name also
# carries the extra CTest label phase11, which sh scripts/preflight-phase11.sh
# compares with this block. One name per line, closing quote on the last name.
PHASE11_TESTS='repo.abi-header
repo.abi-status-classes
repo.abi-selftest
unit.core.api.abi-version
unit.core.api.poison
unit.core.api.refusals-never-poison
unit.core.api.reentrant
unit.core.api.null-machine
unit.core.api.defect-sites
unit.core.api.bus-carve-out
unit.core.api.reset
unit.core.api.unload
unit.core.api.not-ready-table
unit.core.api.output-status
repo.api-init-guard
repo.api-init-guard-selftest
repo.abi-prefix
repo.stale-freeze-text
repo.stale-freeze-text-selftest
unit.core.api.handshake
unit.core.api.struct-size
install.setup
installed.consumer.build
installed.consumer.smoke
installed.consumer.composite
installed.consumer.literals
installed.consumer.three-way
installed.consumer.ops-lifetime
installed.consumer.ops-handshake
installed.consumer.ops-struct-size
installed.consumer.ops-profile
installed.consumer.ops-admission
installed.consumer.ops-input
installed.consumer.ops-advance
installed.consumer.ops-reset
installed.consumer.ops-unload
installed.consumer.ops-rings
installed.consumer.ops-text
installed.consumer.ops-save
installed.consumer.ops-state
installed.consumer.ops-queries
installed.consumer.ops-trace
installed.consumer.ops-bus
installed.consumer.ops-poison-query
installed.consumer.hostloop
installed.consumer.hostloop-cadence
installed.consumer.hostloop-delay
installed.consumer.two-instance
installed.consumer.sequence
installed.controls.missing-package
installed.controls.version-mismatch-minor
installed.controls.version-mismatch-patch
installed.controls.visible-source-tree
installed.controls.visible-source-tree-seed
installed.controls.doctored-header-abi
installed.controls.doctored-header-size
installed.controls.relocated-spaces
installed.controls.symbol-collision
installed.controls.plain-cc
repo.consumer-include-guard
repo.consumer-include-guard-selftest
repo.abi-layout
install.abi-header
install.abi-layout
install.abi-symbols
install.abs-paths
api04.members
api04.disasm
api04.headers
api04.seeded
unit.core.state.v26-z-product-bound
repo.installed-case-map
repo.abi-freeze-record
repo.abi-freeze-selftest
harness.phase11-qualification'

# Phase 12 names (minimal host, title and final bind): every name also carries the
# extra CTest label phase12, which sh scripts/preflight-phase12.sh compares with this
# block. One name per line, closing quote on the last name; each later plan appends
# the names it registers.
PHASE12_TESTS='harness.title-oracle
runner.title-two-run
controls.real.title-wrong-input
controls.real.title-refused-frame
installed.consumer.title
installed.consumer.title-persist
installed.consumer.title-refused
host.pump.build
host.pump.drain-order
host.pump.clock
host.pump.stall
host.pump.title-two-speeds
host.pump.input-map
host.pump.script
host.pump.frames
repo.host-include-guard
repo.host-include-guard-selftest
repo.host-isolation
repo.host-policy
repo.host-policy-selftest
repo.p12-mutant-anchors
repo.api07-evaluation
unit.core.api.abi-major-rule
installed.controls.version-mismatch-major
harness.phase12-qualification'

# Phase 13 names (corpus and queue transport): every name also carries the extra CTest
# label phase13. One name per line, closing quote on the last name; each later plan
# appends the names it registers.
PHASE13_TESTS='repo.planning-readers
repo.plan-lint-selftest
repo.preflight-selftest
unit.core.carry.perspective-copies
unit.core.carry.video-payload
repo.ucode-fetch-selftest
repo.ucode-admission
repo.ucode-qualify
repo.ucode-build-controls
repo.ucode-scan-extract
unit.core.ucode.probe
repo.ucode-refusal-scan
repo.ucode-scan-selftest
install.abi-1.0-consumer
unit.core.profile.v27-predicates
unit.core.profile.v27-registry
unit.core.profile.v27-differential
unit.core.digest.v27-completeness
unit.core.digest.v27-strip-differential
unit.core.state.v27-hostile-import
unit.core.state.v27-zimage
unit.core.profile.v27-identity
unit.core.profile.v27-predicate-matrix
unit.core.state.v27-roundtrip
unit.core.state.v27-retail-roundtrip
repo.state-decode-v3
repo.provisional-profiles
unit.core.rsp.break-resume
unit.core.rsp.sp-pc-discard
unit.core.rsp.status-mask
unit.core.rsp.resume-legacy
unit.core.rsp.dma-beat.skip-count
unit.core.rsp.dma-beat.dmem-out-store
unit.core.rsp.dma-beat.active-pc
unit.core.rsp.dma-beat.delay-slot
unit.core.rsp.dma-beat.bound
unit.core.rsp.dma-beat.full-queue
unit.core.rsp.dma-beat.rsp-issued
unit.core.rsp.dma-beat.legacy-unchanged
repo.qtrace-oracle-selftest
repo.qtrace-qualify
unit.core.qtrace.observe
repo.qtrace-check
repo.qtrace-controls'

# Phase 14 names (mixer to the audio interface): every name also carries the extra CTest
# label phase14. One name per line, closing quote on the last name; each later plan
# appends the names it registers.
PHASE14_TESTS='unit.core.ai.start-interrupt.idle-start
unit.core.ai.start-interrupt.enable-after-queue
unit.core.ai.start-interrupt.queued-behind-active
unit.core.ai.start-interrupt.refused-write
unit.core.ai.start-interrupt.completion-to-idle
unit.core.ai.start-interrupt.pause-resume
unit.core.ai.start-interrupt.ack-keeps-others
unit.core.ai.start-interrupt.legacy-unchanged
repo.qmix-model-selftest
repo.qmix-qualify
unit.core.qmix.observe
repo.qmix-check
repo.qmix-controls
unit.core.state.v27-microcode.split-qtrace
unit.core.state.v27-microcode.split-qmix
unit.core.state.v27-microcode.import-qtrace
unit.core.state.v27-microcode.import-qmix
unit.core.state.v27-microcode.doctored-blob
repo.qmix-variants-selftest
unit.core.qmix.variants-observe
repo.qmix-variants-check'

# Phase 15 names (rdpq command stream and close): every name also carries the extra CTest
# label phase15. One name per line, closing quote on the last name; each later plan
# appends the names it registers.
PHASE15_TESTS='unit.core.dpc.latch-start
unit.core.dpc.start-while-busy
unit.core.dpc.incremental-end
unit.core.dpc.zero-length
unit.core.dpc.busy-until-syncfull
unit.core.dpc.refused-writes
unit.core.dpc.legacy-unchanged
unit.core.state.v27-dpc.cut-export
unit.core.state.v27-dpc.import-doctored
unit.core.rdp-family.detached-colour-image
unit.core.rdp-family.noop
unit.core.rdp-family.syncfull-interrupt-once
unit.core.rdp-family.legacy-refusals
unit.core.state.v27-detached-colour
repo.qrdpq-checker-selftest
repo.qrdpq-qualify
unit.core.qrdpq.observe
repo.qrdpq-check
repo.qrdpq-controls
unit.core.rsp-family.dest-bits
unit.core.rsp-family.ldv-element4
unit.core.rsp-family.decode-legacy
unit.core.rsp-family.vsar-raw-slices
unit.core.rsp-family.acc48-multiply
unit.core.rsp-family.acc-legacy
repo.qtri-model-selftest
repo.qtri-qualify
unit.core.rdp-family.triangle-edges
unit.core.rdp-family.triangle-lft-left
unit.core.rdp-family.triangle-legacy
unit.core.qtri.observe
repo.qtri-check
repo.qtri-controls
repo.claim-wording'

# Phase 16 names (audited guest build and first run): the phase registers no
# standalone CTest. Its checks live in scripts/tests/test_phase16_contract.py
# and the qualification scripts, so this block stays empty and in phase order.
PHASE16_TESTS=''

# Phase 17 names (exact ROM boot and bounded result): both are registered
# unconditionally. runner.phase17-observe is omitted because it exists only
# under T64_ENABLE_PHASE17_LOCAL, and test_phase17_pif_admission is
# intentionally not a default CTest. One name per line, closing quote on the
# last name.
PHASE17_TESTS='unit.core.phase17-admission
runner.real-run-v1'

# Phase 18 names (qualification and claim boundaries): the strict receipt
# validator's seeded-defect selftest. One name per line, closing quote on the
# last name.
PHASE18_TESTS='repo.phase18-receipt'

# Phase 19 registers no new CTest names.
# Phase 20 names: the release workflow policy checker and its selftest, plus
# the Steam Deck document/ES-DE XML checker and its seeded-mutation selftest.
# One name per line.
PHASE20_TESTS='repo.release-workflow
repo.release-workflow-selftest
repo.release-docs
repo.release-docs-selftest'

# Phase 22 names (retail admission and first guest instruction): the retail
# profile identity/predicate/hash pin test, the CIC classifier and
# transactional admission seam test, the retail boot entry/bounds test, the
# local probe harness, its shared decode/format component test, and the local
# wrapper's privacy/permission harness. One name per line, closing quote on the
# last name.
PHASE22_TESTS='unit.core.retail-profile
unit.core.retail-admission
unit.core.retail-boot
harness.retail.probe
unit.tool.retail-probe-format
harness.retail.check'

# Phase 23 names (retail milestone evidence): the long-run milestone wrapper's
# privacy, permission and verdict harness, the device-refused bus trace unit
# case, the authored boot-steps path case, and the host's demo-then-retail
# profile retry and sanitized receipt cases. The probe's format cases remain
# registered under unit.tool.retail-probe-format. One name per line, closing
# quote on the last name.
PHASE23_TESTS='harness.retail.milestone-check
harness.retail.title-mode
unit.core.vi.scanout-scale
unit.core.retail-refusal-trace
unit.core.retail-boot-steps
unit.core.retail-save
unit.core.retail-input
host.sdl.retail-retry
host.sdl.receipt'

CPU_COVERAGE_OPCODES='ADD
ADDU
SUB
SUBU
ADDI
ADDIU
DADD
DADDU
DSUB
DSUBU
DADDI
DADDIU
AND
OR
XOR
NOR
ANDI
ORI
XORI
LUI
SLT
SLTU
SLTI
SLTIU
SLL
SRL
SRA
SLLV
SRLV
SRAV
DSLLV
DSRLV
DSRAV
DSLL
DSRL
DSRA
DSLL32
DSRL32
DSRA32
MULT
MULTU
DIV
DIVU
DMULT
DMULTU
DDIV
DDIVU
MFHI
MFLO
MTHI
MTLO
SYNC
TEQ
TNE
TGE
TGEU
TLT
TLTU
TGEI
TGEIU
TLTI
TLTIU
TEQI
TNEI
J
JAL
JR
JALR
BEQ
BNE
BLEZ
BGTZ
BEQL
BNEL
BLEZL
BGTZL
BLTZ
BGEZ
BLTZL
BGEZL
BLTZAL
BGEZAL
BLTZALL
BGEZALL'

ASAN_ONLY='fuzz.rom-admission
sanitizer.negative-control'

usage() {
  echo "Usage: sh scripts/check-test-inventory.sh --preset gate|asan" >&2
  echo "       sh scripts/check-test-inventory.sh --selftest" >&2
}

expected_names() {
  _preset=$1
  case $_preset in
    gate) _extra= ;;
    asan) _extra=$ASAN_ONLY ;;
    *) echo "unsupported preset: $_preset" >&2; return 2 ;;
  esac
  {
    printf '%s\n' "$BASELINE_CORE" "$BASELINE_CONTROLS" "$PHASE02_TESTS" "$PHASE03_TESTS" "$PHASE04_TESTS" "$PHASE05_TESTS" "$PHASE06_TESTS" "$PHASE07_TESTS" "$PHASE08_TESTS" "$PHASE09_TESTS" "$PHASE10_TESTS" "$PHASE11_TESTS" "$PHASE12_TESTS" "$PHASE13_TESTS" "$PHASE14_TESTS" "$PHASE15_TESTS" "$PHASE16_TESTS" "$PHASE17_TESTS" "$PHASE18_TESTS" "$PHASE20_TESTS" "$PHASE22_TESTS" "$PHASE23_TESTS" "$_extra"
  } | awk 'NF' | sort
}

count_names() {
  printf '%s\n' "$1" | awk 'NF { count++ } END { print count+0 }'
}

check_cpu_coverage() {
  _coverage_file=$1
  _parsed="$TMP_ROOT/cpu-coverage.parsed"
  _cpu_cov_expected="$TMP_ROOT/cpu-coverage.expected"
  _cpu_cov_actual="$TMP_ROOT/cpu-coverage.actual"
  if ! awk '
    /<!-- CPU-COVERAGE-START -->/ { if (inside || started) bad=1; inside=1; started=1; next }
    /<!-- CPU-COVERAGE-END -->/ { if (!inside || ended) bad=1; inside=0; ended=1; next }
    inside && /^\|/ {
      row=$0
      sub(/^\|/, "", row)
      sub(/\|$/, "", row)
      count=split(row, field, "|")
      for (i=1; i<=count; i++) gsub(/^[[:space:]]+|[[:space:]]+$/, "", field[i])
      if (field[1] == "Opcode") next
      if (count != 4) { print "malformed CPU coverage row"; bad=1; next }
      if (field[1] == "---") next
      for (i=1; i<=4; i++) {
        if (field[i] == "") { print "blank CPU coverage field: " field[1]; bad=1 }
      }
      print field[1] "|" field[2] "|" field[3] "|" field[4]
    }
    END {
      if (!started || !ended || inside) { print "missing CPU coverage markers"; bad=1 }
      if (bad) exit 1
    }
  ' "$_coverage_file" >"$_parsed"; then
    cat "$_parsed"
    echo "CPU coverage table invalid: $_coverage_file"
    return 1
  fi

  _cpu_cov_duplicates=$(cut -d '|' -f 1 "$_parsed" | sort | uniq -d)
  if [ "$_cpu_cov_duplicates" ]; then
    echo "duplicate CPU coverage row: $(printf '%s\n' "$_cpu_cov_duplicates" | sed -n '1p')"
    return 1
  fi
  printf '%s\n' "$CPU_COVERAGE_OPCODES" | sort >"$_cpu_cov_expected"
  cut -d '|' -f 1 "$_parsed" | sort >"$_cpu_cov_actual"
  _cpu_cov_missing=$(comm -23 "$_cpu_cov_expected" "$_cpu_cov_actual" | sed -n '1p')
  if [ "$_cpu_cov_missing" ]; then
    echo "missing required CPU opcode row: $_cpu_cov_missing"
    return 1
  fi
  _cpu_cov_unexpected=$(comm -13 "$_cpu_cov_expected" "$_cpu_cov_actual" | sed -n '1p')
  if [ "$_cpu_cov_unexpected" ]; then
    echo "unexpected CPU opcode row: $_cpu_cov_unexpected"
    return 1
  fi

  while IFS='|' read -r _opcode _encoding _case _cpu_cov_source; do
    case $_encoding in
      SPECIAL*)
        _encoding_token=$(printf '%s\n' "$_encoding" | sed -n 's/.*\(0x[0-9a-f][0-9a-f]*\).*/\1/p')
        _encoding_token="${_encoding_token}u"
        if ! grep -F "$_encoding_token" core/tests/test_cpu_integer.c >/dev/null 2>&1; then
          echo "CPU encoding missing from test source: $_opcode ($_encoding)"
          return 1
        fi
        ;;
      opcode*)
        _encoding_token=$(printf '%s\n' "$_encoding" | sed -n 's/.*\(0x[0-9a-f][0-9a-f]*\).*/\1/p')
        _encoding_token="${_encoding_token}u"
        if ! grep -F "$_encoding_token" core/tests/test_cpu_integer.c >/dev/null 2>&1; then
          echo "CPU encoding missing from test source: $_opcode ($_encoding)"
          return 1
        fi
        ;;
      REGIMM*)
        _suboperation=$(printf '%s\n' "$_encoding" | sed -n 's/.*\(0x[0-9a-f][0-9a-f]*\).*/\1/p')
        _suboperation_decimal=$(( _suboperation ))
        if ! grep -E "ENCODE_I\\(0x01u, [0-9]+u, ${_suboperation_decimal}u," core/tests/test_cpu_integer.c >/dev/null 2>&1; then
          echo "CPU REGIMM encoding missing from test source: $_opcode ($_encoding)"
          return 1
        fi
        ;;
      *)
        echo "unsupported CPU encoding format: $_opcode ($_encoding)"
        return 1
        ;;
    esac
    if ! grep -F "${_case}}," core/tests/test_cpu_integer.c >/dev/null 2>&1; then
      echo "CPU test case is not registered: $_opcode ($_case)"
      return 1
    fi
  done <"$_parsed"
  _cpu_cov_count=$(awk 'NF { count++ } END { print count+0 }' "$_cpu_cov_actual")
  echo "CPU instruction coverage PASS opcodes=$_cpu_cov_count"
}

cpu_coverage_selftest() {
  _source="docs/spec/cpu-instruction-coverage.md"
  _missing_row="$TMP_ROOT/cpu-missing-row.md"
  _missing_encoding="$TMP_ROOT/cpu-missing-encoding.md"
  _missing_case="$TMP_ROOT/cpu-missing-case.md"
  _missing_source="$TMP_ROOT/cpu-missing-source.md"
  cp "$_source" "$_missing_row"
  awk '!/^\| ADD \|/' "$_source" >"$_missing_row"
  if check_cpu_coverage "$_missing_row" >"$TMP_ROOT/coverage.out" 2>&1 ||
     ! grep -F 'missing required CPU opcode row: ADD' "$TMP_ROOT/coverage.out" >/dev/null 2>&1; then
    echo "CPU coverage selftest failed: missing opcode row was accepted" >&2
    cat "$TMP_ROOT/coverage.out" >&2
    return 1
  fi
  awk -F '|' -v OFS='|' '/^\| ADD \|/ { $3=" " } { print }' "$_source" >"$_missing_encoding"
  if check_cpu_coverage "$_missing_encoding" >"$TMP_ROOT/coverage.out" 2>&1 ||
     ! grep -F 'blank CPU coverage field: ADD' "$TMP_ROOT/coverage.out" >/dev/null 2>&1; then
    echo "CPU coverage selftest failed: blank encoding was accepted" >&2
    cat "$TMP_ROOT/coverage.out" >&2
    return 1
  fi
  awk -F '|' -v OFS='|' '/^\| ADD \|/ { $4=" test_missing_case " } { print }' "$_source" >"$_missing_case"
  if check_cpu_coverage "$_missing_case" >"$TMP_ROOT/coverage.out" 2>&1 ||
     ! grep -F 'CPU test case is not registered: ADD' "$TMP_ROOT/coverage.out" >/dev/null 2>&1; then
    echo "CPU coverage selftest failed: missing test case was accepted" >&2
    cat "$TMP_ROOT/coverage.out" >&2
    return 1
  fi
  awk -F '|' -v OFS='|' '/^\| ADD \|/ { $5=" " } { print }' "$_source" >"$_missing_source"
  if check_cpu_coverage "$_missing_source" >"$TMP_ROOT/coverage.out" 2>&1 ||
     ! grep -F 'blank CPU coverage field: ADD' "$TMP_ROOT/coverage.out" >/dev/null 2>&1; then
    echo "CPU coverage selftest failed: missing expected source was accepted" >&2
    cat "$TMP_ROOT/coverage.out" >&2
    return 1
  fi
  echo "CPU coverage selftest PASS missing-row missing-encoding missing-case missing-source"
}

compare_inventory() {
  _preset=$1
  _test_dir=$2
  _expected=$(expected_names "$_preset") || return 1
  _expected_count=$(count_names "$_expected")
  if [ "${CPU_COVERAGE_CHECKED:-0}" != 1 ]; then
    if ! check_cpu_coverage docs/spec/cpu-instruction-coverage.md; then
      return 1
    fi
  fi
  _CTEST_PROCESSES=$((_CTEST_PROCESSES + 1))
  if [ "$_test_dir" ]; then
    if ! ctest --test-dir "$_test_dir" -N >"$TMP_ROOT/ctest.out" 2>&1; then
      echo "inventory enumeration error: ctest failed for $_test_dir"
      cat "$TMP_ROOT/ctest.out"
      return 1
    fi
  else
    if ! ctest --preset "$_preset" -N >"$TMP_ROOT/ctest.out" 2>&1; then
      echo "inventory enumeration error: ctest failed for preset $_preset"
      cat "$TMP_ROOT/ctest.out"
      return 1
    fi
  fi

  if ! awk '
    /^[[:space:]]*Test[[:space:]]+#[0-9][0-9]*:[[:space:]]/ {
      name=$0
      sub(/^[[:space:]]*Test[[:space:]]+#[0-9][0-9]*:[[:space:]]*/, "", name)
      if (name ~ / \(Disabled\)$/) {
        sub(/ \(Disabled\)$/, "", name)
        kind="DISABLED"
      } else {
        kind="TEST"
      }
      if (name !~ /^[A-Za-z0-9._-]+$/) { invalid=1 }
      print kind, name
      count++
    }
    /^Total Tests:[[:space:]]*[0-9]+$/ { total=$NF; total_lines++ }
    END {
      if (invalid) exit 2
      if (total_lines != 1 || total != count) exit 2
      if (count == 0) { print "EMPTY"; exit 0 }
    }
  ' "$TMP_ROOT/ctest.out" >"$TMP_ROOT/parsed.out"; then
    echo "inventory enumeration error: malformed or incomplete ctest -N output"
    cat "$TMP_ROOT/ctest.out"
    return 1
  fi

  if grep '^EMPTY$' "$TMP_ROOT/parsed.out" >/dev/null 2>&1; then
    echo "empty inventory: ctest enumerated no tests"
    return 1
  fi
  _disabled=$(awk '$1 == "DISABLED" { print $2; exit }' "$TMP_ROOT/parsed.out")
  if [ "$_disabled" ]; then
    echo "disabled required test: $_disabled"
    return 1
  fi

  _actual=$(awk '$1 == "TEST" { print $2 }' "$TMP_ROOT/parsed.out" | sort)
  _duplicates=$(printf '%s\n' "$_actual" | sort | uniq -d)
  if [ "$_duplicates" ]; then
    echo "duplicate test registration: $(printf '%s\n' "$_duplicates" | sed -n '1p')"
    return 1
  fi

  printf '%s\n' "$_expected" >"$TMP_ROOT/expected.sorted"
  printf '%s\n' "$_actual" >"$TMP_ROOT/actual.sorted"
  _missing=$(comm -23 "$TMP_ROOT/expected.sorted" "$TMP_ROOT/actual.sorted" | sed -n '1p')
  if [ "$_missing" ]; then
    echo "missing required test: $_missing"
    return 1
  fi
  _unexpected=$(comm -13 "$TMP_ROOT/expected.sorted" "$TMP_ROOT/actual.sorted" | sed -n '1p')
  if [ "$_unexpected" ]; then
    echo "unexpected test: $_unexpected"
    return 1
  fi
  if [ "$(count_names "$_actual")" -ne "$_expected_count" ]; then
    echo "inventory count mismatch: expected $_expected_count, measured $(count_names "$_actual")"
    return 1
  fi
  echo "test inventory PASS preset=$_preset count=$_expected_count"
}

write_ctest_tree() {
  _tree=$1
  _names=$2
  _skip=${3:-}
  mkdir -p "$_tree"
  printf '%s\n' "$_names" | while IFS= read -r _name; do
    [ "$_name" ] || continue
    case " $_skip " in *" $_name "*) continue ;; esac
    printf 'add_test(%s "/bin/sh" "-c" "exit 0")\n' "$_name"
  done >"$_tree/CTestTestfile.cmake"
}

selftest_rejection() {
  _preset=$1
  _tree=$2
  _pattern=$3
  if compare_inventory "$_preset" "$_tree" >"$TMP_ROOT/selftest.out" 2>&1; then
    echo "selftest failed: checker accepted $_pattern" >&2
    return 1
  fi
  if ! grep -F "$_pattern" "$TMP_ROOT/selftest.out" >/dev/null 2>&1; then
    echo "selftest failed: expected rejection '$_pattern'" >&2
    cat "$TMP_ROOT/selftest.out" >&2
    return 1
    return 1
  fi
}

# Every removal goes through the one comm path of compare_inventory, so a bounded
# set of removals keeps every failure class: the first, a middle and the last name,
# both members of the first adjacent prefix pair (one name a prefix of the next,
# each removed on its own),
# and for the asan preset one name that only that preset requires.
run_mode_selftest() {
  _preset=$1
  _expected=$(expected_names "$_preset")
  _count=$(count_names "$_expected")
  _full="$TMP_ROOT/$_preset/full"
  write_ctest_tree "$_full" "$_expected"
  compare_inventory "$_preset" "$_full" >/dev/null

  _first=$(printf '%s\n' "$_expected" | sed -n '1p')
  _middle=$(printf '%s\n' "$_expected" | sed -n "$(( (_count + 1) / 2 ))p")
  _last=$(printf '%s\n' "$_expected" | sed -n "${_count}p")
  _pair=$(printf '%s\n' "$_expected" | awk 'NR > 1 && !found && index($0, prev) == 1 { print prev; print $0; found=1 } { prev=$0 }')
  if [ -z "$_pair" ]; then
    echo "selftest failed: no adjacent prefix pair in the expected names of preset $_preset" >&2
    return 1
  fi
  _removals="$_first
$_middle
$_last
$_pair"
  if [ "$_preset" = asan ]; then
    _removals="$_removals
$(printf '%s\n' "$ASAN_ONLY" | sed -n '1p')"
  fi

  _removed=0
  _n=0
  printf '%s\n' "$_removals" >"$TMP_ROOT/$_preset.removals"
  while IFS= read -r _set; do
    _n=$((_n + 1))
    _tree="$TMP_ROOT/$_preset/remove-$_n"
    write_ctest_tree "$_tree" "$_expected" "$_set"
    selftest_rejection "$_preset" "$_tree" "missing required test: $_set"
    _removed=$((_removed + 1))
  done <"$TMP_ROOT/$_preset.removals"
  echo "inventory selftest removals preset=$_preset controls=$_removed names=$_count"
  _TOTAL_REMOVED=$((_TOTAL_REMOVED + _removed))
}

selftest() {
  _TOTAL_REMOVED=0
  _CTEST_PROCESSES=0
  check_cpu_coverage docs/spec/cpu-instruction-coverage.md
  CPU_COVERAGE_CHECKED=1
  cpu_coverage_selftest
  run_mode_selftest gate
  run_mode_selftest asan

  _names=$(expected_names gate)
  _dupe="$TMP_ROOT/duplicate"
  write_ctest_tree "$_dupe" "$_names"
  printf 'add_test(unit.common "/bin/sh" "-c" "exit 0")\n' >>"$_dupe/CTestTestfile.cmake"
  selftest_rejection gate "$_dupe" "duplicate test registration: unit.common"

  _unexpected="$TMP_ROOT/unexpected"
  write_ctest_tree "$_unexpected" "$_names"
  printf 'add_test(selftest.unexpected "/bin/sh" "-c" "exit 0")\n' >>"$_unexpected/CTestTestfile.cmake"
  selftest_rejection gate "$_unexpected" "unexpected test: selftest.unexpected"

  _disabled="$TMP_ROOT/disabled"
  write_ctest_tree "$_disabled" "$_names"
  printf 'set_tests_properties(unit.common PROPERTIES DISABLED TRUE)\n' >>"$_disabled/CTestTestfile.cmake"
  selftest_rejection gate "$_disabled" "disabled required test: unit.common"

  _empty="$TMP_ROOT/empty"
  mkdir -p "$_empty"
  : >"$_empty/CTestTestfile.cmake"
  selftest_rejection gate "$_empty" "empty inventory:"

  _error="$TMP_ROOT/enumeration-error"
  mkdir -p "$_error"
  printf 'include("missing-inventory-testfile.cmake")\n' >"$_error/CTestTestfile.cmake"
  selftest_rejection gate "$_error" "inventory enumeration error:"

  if [ "$_CTEST_PROCESSES" -ne "$SELFTEST_CTEST_PROCESSES" ]; then
    echo "selftest failed: ctest processes $_CTEST_PROCESSES, the bound is $SELFTEST_CTEST_PROCESSES" >&2
    return 1
  fi
  echo "selftest removal_controls=$_TOTAL_REMOVED malformed_controls=5 ctest_processes=$_CTEST_PROCESSES"
}

# The selftest runs a constant number of ctest processes per run: per preset one
# accept control plus the removal controls, then the five malformed controls once.
SELFTEST_CTEST_PROCESSES=18
_CTEST_PROCESSES=0

ROOT=$(cd "$(dirname "$0")/.." && pwd -P)
cd "$ROOT"
TMP_ROOT=$(mktemp -d "${TMPDIR:-/tmp}/t64-test-inventory.XXXXXX")
trap 'rm -rf "$TMP_ROOT"' 0 HUP INT TERM

case ${1:-} in
  --preset)
    [ "$#" -eq 2 ] || { usage; exit 2; }
    compare_inventory "$2" ""
    ;;
  --selftest)
    [ "$#" -eq 1 ] || { usage; exit 2; }
    selftest
    ;;
  *) usage; exit 2 ;;
esac
