#!/usr/bin/env python3
"""Strict validator for the Phase 18 qualification receipt (EVID-01, plan 18-07).

The Phase 18 receipt is a portable, mechanically reviewable binding of the
qualifying evidence: the exact ROM/IPL3 and source identity, the SDK/toolchain,
the profile descriptor, the pre-registered expected contract, the runner build,
the exact invocation, the canonical observations, the eight-class control
inventory, the before/after continuity sweeps, the sanitizer subset, the
hosted-regression lane, the claims, the preserved prior diagnostic, the scans
and the completed requirements.

Rules (each finding is one line "receipt: RULE detail"):

  schema               schema is not t64.phase18-qualification / version not 1
  unknown-key          a key outside the exact allowlist of an object
  missing-key          a required key is absent
  duplicate-key        the same key appears twice in one JSON object
  type-error           an object/array/scalar has the wrong JSON type
  digest-format        a sha256 is not exactly 64 lowercase hex digits
  u64-string           a u64 counter is not a decimal string
  path-safety          a path is absolute, home-relative, parent-traversing,
                       or names a private build workspace
  contract-sha         contract.sha256 disagrees with fixtures/phase18/contract.json
  sealed-hash          a sealed Phase 16/17 reference hash is not the pinned value
  runner-build-id      core_build_id / runner_build_id is not prefix + its digest
  mode-selectors       invocation.mode_selectors is not the exact long-form pair
  bound                invocation.bound is not 3125000
  invocation-count     invocation.invocation_count is not 1
  invocation-scope     invocation_count_scope is not recorded-run
  candidate-invocations candidate_invocations is not 2
  observations         a canonical observation differs from the qualifying run
  inventory-classes    the eight control classes are not exactly one each
  control-pass-verdict a control is pass-eligible or its observed verdict is pass
  sweep-legacy-profiles a sweep does not cover 29 legacy profiles
  sweep-changed-old    a sweep reports a changed old profile
  sweep-differences    a sweep reports a nonzero comparison difference
  sanitizer-lane       the sanitizer record does not enable the Phase 17 local build
  sanitizer-names      the sanitizer subset is not 13 unique names
  sanitizer-detection  the sanitizer detection control did not detect
  preflight-missing    the preflight block is absent
  preflight-sha        preflight.sha256 disagrees with docs/evidence/phase18-preflight.json
  prior-diagnostic-path prior_diagnostic.path is not docs/evidence/phase17-attempt-12.json
  prior-diagnostic-sha prior_diagnostic.sha256 disagrees with that file
  prior-diagnostic-qualifying prior_diagnostic.qualifying is not false
  local-only           ci.local_only is not true
  hosted-purpose       a hosted run is not purpose regression
  cold-measurement     cold_measurement status or measured values are invalid
  scans                a pii/rights/provenance scan count is not zero
  requirements         requirements_completed is not exactly the four Phase 18 ids

Usage: check-phase18-receipt.py (--selftest | RECEIPT)
  --selftest    run the seeded-defect cases: each seeded defect must be
                reported with its own rule and the clean case with none
  RECEIPT       validate a committed receipt path
Exit: 0 clean, 1 findings, 2 usage error or a missing/unreadable input.
Standard library only; run with `python3 -B`. No jq.
"""

import argparse
import copy
import hashlib
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

SCHEMA = "t64.phase18-qualification"
SCHEMA_VERSION = 1

CONTRACT_PATH = "fixtures/phase18/contract.json"
INVENTORY_PATH = "fixtures/phase18/case-inventory.json"
PREFLIGHT_PATH = "docs/evidence/phase18-preflight.json"
PRIOR_PATH = "docs/evidence/phase17-attempt-12.json"
BEFORE_PATH = "docs/evidence/phase18-before-sweep.json"
AFTER_PATH = "docs/evidence/phase18-after-sweep.json"
CLAIMS_PATH = "docs/claims/v14.md"
SDK_LOCK_PATH = "fixtures/phase16/sdk-lock.json"

ROM_SHA = "bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979"
ELF_SHA = "786caf5e964232250c5da3351f5e49bed17fdcc85f9b33ca6d9db0f62544205f"
PROFILE_SHA = "ee17212605ba22f9237c6499d2a13cbbc701f272ffd4b55ca5bf632fa5d943e1"
BOOT_POLICY_SHA = "ce07ed0756f4ef8799a963941f136c1e8664acb11ff5c16bc5f13efc521e364b"
SDK_LOCK_SHA = "287026069f3b29ce229285b88b70de1f2749169439c6ccaefea7579f3a6de4ee"
TRANSCRIPT_SHA = "96d7cb0584792a14719128b35d2ce224367d1ad6c395daf21d9c2a6a88a18563"

SEALED_P16_CONTRACT = "ac00a0de09ffe5cde68b741a6060b956d346f77a1efb0c2f5bdb59852768940a"
SEALED_P16_RUN_BINDING = "c855ddb236b3a3fefb890fa5bfc3c0934c62cc76dd43f5b8d9e6205f07c70b96"
SEALED_P17_RUN_BINDING = "dbcc7f2345486867cd3a42b85b517b2d863858faf2274b1636a3f04f081f679c"
PHASE15_BASE = "00fd12eabc26a86b1166d5126ff9a836f43cbf53"

CORE_BUILD_SHA = "42a7e6fc02a6396e75cca7e51bd207748c6157b9d37028b8cc0ea7fec3fd1875"
RUNNER_BUILD_SHA = "9f59189296f91b8e30914d008361c9598aca4098d3f3a68385820364a22cb1d9"
RUNNER_SOURCE_SHA = "be1c6018a881eb2cb6a0ebd3d7d2e74f7aa50f8b5e72040194243eedc91fab10"

LONGFORM_BOUND = 3125000
WALL_MS = 30000
GUEST_TICKS = 1124127
COMPLETION_TICK = 1124127
BREAK_CODE = 13
INTERACTIVE_CAP = 600000
LONG_CAP = 4000000
COLD_LIMIT_SECONDS = 750

CLASS_IDS = {
    "guest-failure",
    "wrong-output",
    "missing-output-or-completion",
    "deterministic-guest-tick-timeout",
    "admission-or-execution-refusal",
    "output-overflow",
    "malformed-report",
    "process-or-wall-time-harness-failure",
}

REQUIREMENTS = ["EVID-01", "QUAL-01", "QUAL-02", "CLAIM-01"]
MODE_SELECTORS = ["--real-run-v1", "--qualifying-long-form"]

TOP_KEYS = {
    "schema", "schema_version", "artifact", "toolchain", "profile", "contract",
    "runner", "invocation", "observations", "candidate_invocations",
    "invocation_count_scope", "preflight", "case_inventory", "continuity",
    "sanitizer", "ci", "claims", "prior_diagnostic", "scans",
    "requirements_completed", "audit",
}
REQUIRED_TOP_KEYS = TOP_KEYS - {"audit"}

ARTIFACT_KEYS = {"rom_sha256", "rom_bytes", "source_revision", "source_sha256",
                 "ipl3_sha256", "decoded_elf_sha256"}
TOOLCHAIN_KEYS = {"sdk_lock_path", "sdk_lock_sha256", "package_sha256", "build_recipe"}
PROFILE_KEYS = {"id", "profile_sha256", "boot_policy_sha256"}
CONTRACT_KEYS = {"path", "sha256", "target_ms", "guest_tick_cap", "interactive_cap",
                 "long_cap", "sealed"}
SEALED_KEYS = {"phase16_contract_sha256", "phase16_run_binding_sha256",
               "phase17_run_binding_sha256"}
RUNNER_KEYS = {"runner_build_id", "runner_build_sha256", "runner_source_sha256",
               "core_build_id", "core_build_sha256"}
INVOCATION_KEYS = {"command", "argv", "mode_selectors", "environment", "bound",
                   "wall_ms", "invocation_count", "exit_code"}
OBSERVATION_KEYS = {"host_status", "report_valid", "guest_verdict", "qualifying",
                    "stop_kind", "break_code", "guest_bound", "guest_ticks",
                    "retired", "trace_lost", "completion_tick", "completion_pc",
                    "completion_opcode", "transcript_sha256", "transcript_bytes",
                    "milestones"}
PREFLIGHT_KEYS = {"path", "sha256", "host_status", "report_valid", "guest_verdict",
                  "bound", "guest_ticks", "completion_tick", "stop_kind"}
INVENTORY_KEYS = {"path", "sha256", "classes"}
CLASS_RECORD_KEYS = {"class", "control_id", "observed", "pass_eligible"}
OBSERVED_KEYS = {"host_status", "guest_verdict", "stop_kind"}
CONTINUITY_KEYS = {"before", "after"}
SWEEP_KEYS = {"path", "sha256", "legacy_profiles", "changed_old_profiles",
              "comparison", "phase15_base"}
COMPARISON_KEYS = {"differences"}
BASE_KEYS = {"commit"}
SANITIZER_KEYS = {"t64_enable_phase17_local", "names", "count", "c_flags",
                  "wall_seconds", "failed", "detection"}
DETECTION_KEYS = {"detected"}
CI_KEYS = {"local_only", "preflight", "act", "hosted_runs", "cold_measurement"}
CI_PREFLIGHT_KEYS = {"failed"}
ACT_KEYS = {"listed", "dry_run"}
HOSTED_RUN_KEYS = {"run_id", "purpose", "conclusion"}
COLD_PENDING_KEYS = {"status"}
COLD_MEASURED_KEYS = {"status", "run_id", "head_sha", "measured_seconds",
                      "limit_seconds"}
CLAIMS_KEYS = {"path", "sha256", "profile_limits_corrected",
               "state_container_corrected", "attempt12_corrected"}
PRIOR_KEYS = {"path", "sha256", "diagnostic", "qualifying", "guest_tick_cap",
              "wall_ms", "completion_tick"}
SCANS_KEYS = {"pii", "rights", "provenance"}
AUDIT_KEYS = {"final_head", "gate", "receipt", "sealed_hashes", "open_prs",
              "main_status"}

HEX64 = re.compile(r"[0-9a-f]{64}")
HEX40 = re.compile(r"[0-9a-f]{40}")


class Refusal(Exception):
    """A parse-level refusal (duplicate key) or a missing input."""


def _pairs_hook(pairs):
    seen = set()
    for key, _ in pairs:
        if key in seen:
            raise Refusal("duplicate-key %s" % key)
        seen.add(key)
    return dict(pairs)


def load_text(text):
    return json.loads(text, object_pairs_hook=_pairs_hook)


def _file_sha(relative):
    try:
        with open(os.path.join(ROOT, relative), "rb") as handle:
            return hashlib.sha256(handle.read()).hexdigest()
    except OSError:
        raise Refusal("cannot read %s" % relative)


def _add(findings, rule, detail):
    findings.append((rule, detail))


def _exact(value, keys, where, findings, allow_optional=()):
    if not isinstance(value, dict):
        _add(findings, "type-error", "%s is not an object" % where)
        return False
    extra = set(value) - set(keys)
    missing = set(keys) - set(value) - set(allow_optional)
    for key in sorted(extra):
        _add(findings, "unknown-key", "%s.%s" % (where, key))
    for key in sorted(missing):
        _add(findings, "missing-key", "%s.%s" % (where, key))
    return not extra and not missing


def _digest(value, where, findings, rule="digest-format"):
    if not isinstance(value, str) or not HEX64.fullmatch(value):
        _add(findings, rule, "%s is not 64 lowercase hex" % where)
        return False
    return True


def _u64_string(value, where, findings):
    if not isinstance(value, str) or not value.isdigit():
        _add(findings, "u64-string", "%s is not a decimal string" % where)
        return False
    return True


def _int(value, where, findings):
    if type(value) is not int:
        _add(findings, "type-error", "%s is not an integer" % where)
        return None
    return value


def _safe_path(value, where, findings):
    if not isinstance(value, str) or not value:
        _add(findings, "path-safety", "%s is empty or not a string" % where)
        return False
    if value.startswith("/") or value.startswith("~"):
        _add(findings, "path-safety", "%s is absolute or home-relative" % where)
        return False
    if "\\" in value:
        _add(findings, "path-safety", "%s contains a backslash" % where)
        return False
    parts = value.split("/")
    if any(part in ("", ".", "..") for part in parts):
        _add(findings, "path-safety", "%s has an empty/dot/dot-dot segment" % where)
        return False
    lowered = value.lower()
    if lowered.startswith("build/private") or "private-workspace" in lowered:
        _add(findings, "path-safety", "%s names a private build workspace" % where)
        return False
    return True


def compare(receipt):
    """Return the list of (rule, detail) findings for a parsed receipt."""
    findings = []

    if not isinstance(receipt, dict):
        _add(findings, "type-error", "receipt is not an object")
        return findings
    _exact(receipt, TOP_KEYS, "receipt", findings, allow_optional={"audit"})

    if receipt.get("schema") != SCHEMA or type(receipt.get("schema_version")) is not int \
            or receipt.get("schema_version") != SCHEMA_VERSION:
        _add(findings, "schema", "schema/version is not %s/1" % SCHEMA)

    # artifact
    artifact = receipt.get("artifact")
    if _exact(artifact, ARTIFACT_KEYS, "artifact", findings):
        if artifact.get("rom_sha256") != ROM_SHA:
            _add(findings, "observations", "artifact.rom_sha256 is not the qualified ROM")
        if artifact.get("decoded_elf_sha256") != ELF_SHA:
            _add(findings, "observations", "artifact.decoded_elf_sha256 is not the qualified ELF")
        if _int(artifact.get("rom_bytes"), "artifact.rom_bytes", findings) != 131072:
            _add(findings, "observations", "artifact.rom_bytes is not 131072")
        if not isinstance(artifact.get("source_revision"), str) or \
                not HEX40.fullmatch(artifact["source_revision"]):
            _add(findings, "digest-format", "artifact.source_revision is not 40 hex")
        for key in ("source_sha256", "ipl3_sha256"):
            _digest(artifact.get(key), "artifact.%s" % key, findings)

    # toolchain
    toolchain = receipt.get("toolchain")
    if _exact(toolchain, TOOLCHAIN_KEYS, "toolchain", findings):
        if toolchain.get("sdk_lock_path") != SDK_LOCK_PATH:
            _add(findings, "path-safety", "toolchain.sdk_lock_path is not the SDK lock")
        if toolchain.get("sdk_lock_sha256") != SDK_LOCK_SHA:
            _add(findings, "digest-format", "toolchain.sdk_lock_sha256 is not the pinned lock")
        _digest(toolchain.get("package_sha256"), "toolchain.package_sha256", findings)
        if not isinstance(toolchain.get("build_recipe"), str) or not toolchain["build_recipe"]:
            _add(findings, "type-error", "toolchain.build_recipe is empty")

    # profile
    profile = receipt.get("profile")
    if _exact(profile, PROFILE_KEYS, "profile", findings):
        if profile.get("id") != "ntsc-cart-4m-libdragon-fontfree-v1":
            _add(findings, "observations", "profile.id is not the qualified profile")
        if profile.get("profile_sha256") != PROFILE_SHA:
            _add(findings, "observations", "profile.profile_sha256 is not the pinned profile")
        if profile.get("boot_policy_sha256") != BOOT_POLICY_SHA:
            _add(findings, "observations", "profile.boot_policy_sha256 is not the pinned policy")

    # contract
    contract = receipt.get("contract")
    if _exact(contract, CONTRACT_KEYS, "contract", findings):
        if _safe_path(contract.get("path"), "contract.path", findings) and \
                contract.get("path") != CONTRACT_PATH:
            _add(findings, "path-safety", "contract.path is not the Phase 18 contract")
        if _digest(contract.get("sha256"), "contract.sha256", findings) and \
                contract["sha256"] != _file_sha(CONTRACT_PATH):
            _add(findings, "contract-sha", "contract.sha256 disagrees with the contract file")
        if _int(contract.get("target_ms"), "contract.target_ms", findings) != 50:
            _add(findings, "observations", "contract.target_ms is not 50")
        if _int(contract.get("guest_tick_cap"), "contract.guest_tick_cap", findings) != LONGFORM_BOUND:
            _add(findings, "observations", "contract.guest_tick_cap is not 3125000")
        if _int(contract.get("interactive_cap"), "contract.interactive_cap", findings) != INTERACTIVE_CAP:
            _add(findings, "observations", "contract.interactive_cap is not 600000")
        if _int(contract.get("long_cap"), "contract.long_cap", findings) != LONG_CAP:
            _add(findings, "observations", "contract.long_cap is not 4000000")
        sealed = contract.get("sealed")
        if _exact(sealed, SEALED_KEYS, "contract.sealed", findings):
            for key, want in (("phase16_contract_sha256", SEALED_P16_CONTRACT),
                              ("phase16_run_binding_sha256", SEALED_P16_RUN_BINDING),
                              ("phase17_run_binding_sha256", SEALED_P17_RUN_BINDING)):
                if sealed.get(key) != want:
                    _add(findings, "sealed-hash", "contract.sealed.%s is not pinned" % key)

    # runner
    runner = receipt.get("runner")
    if _exact(runner, RUNNER_KEYS, "runner", findings):
        core_sha = runner.get("core_build_sha256")
        build_sha = runner.get("runner_build_sha256")
        core_ok = _digest(core_sha, "runner.core_build_sha256", findings)
        _digest(build_sha, "runner.runner_build_sha256", findings)
        _digest(runner.get("runner_source_sha256"), "runner.runner_source_sha256", findings)
        if core_ok and runner.get("core_build_id") != "t64-build-v1-" + core_sha:
            _add(findings, "runner-build-id", "runner.core_build_id is not t64-build-v1- + digest")
        if isinstance(build_sha, str) and HEX64.fullmatch(build_sha) and \
                runner.get("runner_build_id") != "t64-runner-v1-" + build_sha:
            _add(findings, "runner-build-id", "runner.runner_build_id is not t64-runner-v1- + digest")

    # invocation
    invocation = receipt.get("invocation")
    if _exact(invocation, INVOCATION_KEYS, "invocation", findings):
        if not isinstance(invocation.get("command"), str) or not invocation["command"]:
            _add(findings, "type-error", "invocation.command is empty")
        argv = invocation.get("argv")
        if not isinstance(argv, list) or not argv or \
                any(not isinstance(item, str) or not item for item in argv):
            _add(findings, "type-error", "invocation.argv is not a non-empty string list")
        if invocation.get("mode_selectors") != MODE_SELECTORS:
            _add(findings, "mode-selectors", "invocation.mode_selectors is not the long-form pair")
        if not isinstance(invocation.get("environment"), dict):
            _add(findings, "type-error", "invocation.environment is not an object")
        if _int(invocation.get("bound"), "invocation.bound", findings) != LONGFORM_BOUND:
            _add(findings, "bound", "invocation.bound is not 3125000")
        if _int(invocation.get("wall_ms"), "invocation.wall_ms", findings) != WALL_MS:
            _add(findings, "observations", "invocation.wall_ms is not 30000")
        if _int(invocation.get("invocation_count"), "invocation.invocation_count", findings) != 1:
            _add(findings, "invocation-count", "invocation.invocation_count is not 1")
        if _int(invocation.get("exit_code"), "invocation.exit_code", findings) != 0:
            _add(findings, "observations", "invocation.exit_code is not 0")

    if _int(receipt.get("candidate_invocations"), "candidate_invocations", findings) != 2:
        _add(findings, "candidate-invocations", "candidate_invocations is not 2")
    if receipt.get("invocation_count_scope") != "recorded-run":
        _add(findings, "invocation-scope", "invocation_count_scope is not recorded-run")

    # observations
    observations = receipt.get("observations")
    if _exact(observations, OBSERVATION_KEYS, "observations", findings):
        checks = (
            ("host_status", "ok"), ("guest_verdict", "pass"),
            ("stop_kind", "break"), ("completion_pc", "ffffffff8000e9a8"),
            ("completion_opcode", "000d000d"), ("transcript_sha256", TRANSCRIPT_SHA),
        )
        for key, want in checks:
            if observations.get(key) != want:
                _add(findings, "observations", "observations.%s is not %s" % (key, want))
        if observations.get("report_valid") is not True:
            _add(findings, "observations", "observations.report_valid is not true")
        if observations.get("qualifying") is not True:
            _add(findings, "observations", "observations.qualifying is not true")
        if observations.get("trace_lost") is not False:
            _add(findings, "observations", "observations.trace_lost is not false")
        if _int(observations.get("break_code"), "observations.break_code", findings) != BREAK_CODE:
            _add(findings, "observations", "observations.break_code is not 13")
        if _int(observations.get("guest_bound"), "observations.guest_bound", findings) != LONGFORM_BOUND:
            _add(findings, "observations", "observations.guest_bound is not 3125000")
        if _int(observations.get("transcript_bytes"), "observations.transcript_bytes", findings) != 23:
            _add(findings, "observations", "observations.transcript_bytes is not 23")
        _u64_string(observations.get("guest_ticks"), "observations.guest_ticks", findings)
        _u64_string(observations.get("retired"), "observations.retired", findings)
        _u64_string(observations.get("completion_tick"), "observations.completion_tick", findings)
        milestones = observations.get("milestones")
        if not isinstance(milestones, list) or not milestones or \
                any(not isinstance(row, dict) or not isinstance(row.get("name"), str)
                    for row in milestones):
            _add(findings, "type-error", "observations.milestones is not a named list")

    # preflight
    if "preflight" not in receipt:
        _add(findings, "preflight-missing", "preflight block is absent")
    else:
        preflight = receipt.get("preflight")
        if _exact(preflight, PREFLIGHT_KEYS, "preflight", findings):
            if _safe_path(preflight.get("path"), "preflight.path", findings) and \
                    preflight.get("path") != PREFLIGHT_PATH:
                _add(findings, "path-safety", "preflight.path is not the preflight file")
            if _digest(preflight.get("sha256"), "preflight.sha256", findings) and \
                    preflight["sha256"] != _file_sha(PREFLIGHT_PATH):
                _add(findings, "preflight-sha", "preflight.sha256 disagrees with the preflight file")
            for key, want in (("host_status", "ok"), ("guest_verdict", "pass"),
                              ("stop_kind", "break")):
                if preflight.get(key) != want:
                    _add(findings, "observations", "preflight.%s is not %s" % (key, want))
            if preflight.get("report_valid") is not True:
                _add(findings, "observations", "preflight.report_valid is not true")
            if _int(preflight.get("bound"), "preflight.bound", findings) != LONGFORM_BOUND:
                _add(findings, "observations", "preflight.bound is not 3125000")
            if _int(preflight.get("guest_ticks"), "preflight.guest_ticks", findings) != GUEST_TICKS:
                _add(findings, "observations", "preflight.guest_ticks is not 1124127")
            if _int(preflight.get("completion_tick"), "preflight.completion_tick", findings) != COMPLETION_TICK:
                _add(findings, "observations", "preflight.completion_tick is not 1124127")

    # case inventory
    inventory = receipt.get("case_inventory")
    if _exact(inventory, INVENTORY_KEYS, "case_inventory", findings):
        if _safe_path(inventory.get("path"), "case_inventory.path", findings) and \
                inventory.get("path") != INVENTORY_PATH:
            _add(findings, "path-safety", "case_inventory.path is not the Phase 18 inventory")
        if _digest(inventory.get("sha256"), "case_inventory.sha256", findings) and \
                inventory["sha256"] != _file_sha(INVENTORY_PATH):
            _add(findings, "contract-sha", "case_inventory.sha256 disagrees with the inventory file")
        classes = inventory.get("classes")
        if not isinstance(classes, list):
            _add(findings, "type-error", "case_inventory.classes is not an array")
        else:
            seen = [row.get("class") for row in classes if isinstance(row, dict)]
            if len(seen) != len(CLASS_IDS) or set(seen) != CLASS_IDS:
                _add(findings, "inventory-classes",
                     "classes are not exactly the eight control ids once each")
            for index, row in enumerate(classes):
                if not _exact(row, CLASS_RECORD_KEYS, "case_inventory.classes[%d]" % index,
                              findings):
                    continue
                observed = row.get("observed")
                if not _exact(observed, OBSERVED_KEYS,
                              "case_inventory.classes[%d].observed" % index, findings):
                    observed = {}
                if row.get("pass_eligible") is not False:
                    _add(findings, "control-pass-verdict",
                         "class %s is pass_eligible" % row.get("class"))
                if observed.get("guest_verdict") == "pass":
                    _add(findings, "control-pass-verdict",
                         "class %s observed a pass" % row.get("class"))

    # continuity
    continuity = receipt.get("continuity")
    if _exact(continuity, CONTINUITY_KEYS, "continuity", findings):
        for label, want_path in (("before", BEFORE_PATH), ("after", AFTER_PATH)):
            sweep = continuity.get(label)
            if not _exact(sweep, SWEEP_KEYS, "continuity.%s" % label, findings):
                continue
            if _safe_path(sweep.get("path"), "continuity.%s.path" % label, findings) and \
                    sweep.get("path") != want_path:
                _add(findings, "path-safety",
                     "continuity.%s.path is not %s" % (label, want_path))
            _digest(sweep.get("sha256"), "continuity.%s.sha256" % label, findings)
            if _int(sweep.get("legacy_profiles"), "continuity.%s.legacy_profiles" % label,
                    findings) != 29:
                _add(findings, "sweep-legacy-profiles",
                     "continuity.%s.legacy_profiles is not 29" % label)
            if _int(sweep.get("changed_old_profiles"),
                    "continuity.%s.changed_old_profiles" % label, findings) != 0:
                _add(findings, "sweep-changed-old",
                     "continuity.%s.changed_old_profiles is not 0" % label)
            comparison = sweep.get("comparison")
            if _exact(comparison, COMPARISON_KEYS, "continuity.%s.comparison" % label,
                      findings):
                if _int(comparison.get("differences"),
                        "continuity.%s.comparison.differences" % label, findings) != 0:
                    _add(findings, "sweep-differences",
                         "continuity.%s.comparison.differences is not 0" % label)
            base = sweep.get("phase15_base")
            if _exact(base, BASE_KEYS, "continuity.%s.phase15_base" % label, findings):
                if base.get("commit") != PHASE15_BASE:
                    _add(findings, "sweep-legacy-profiles",
                         "continuity.%s.phase15_base.commit is not the fixed Phase 15 base" % label)

    # sanitizer
    sanitizer = receipt.get("sanitizer")
    if _exact(sanitizer, SANITIZER_KEYS, "sanitizer", findings):
        if sanitizer.get("t64_enable_phase17_local") is not True:
            _add(findings, "sanitizer-lane",
                 "sanitizer doesn't enable T64_ENABLE_PHASE17_LOCAL")
        names = sanitizer.get("names")
        if not isinstance(names, list) or len(names) != 13 or len(set(names)) != 13 or \
                any(not isinstance(name, str) or not name for name in names):
            _add(findings, "sanitizer-names", "sanitizer names are not 13 unique strings")
        if _int(sanitizer.get("count"), "sanitizer.count", findings) != 13:
            _add(findings, "sanitizer-names", "sanitizer.count is not 13")
        if _int(sanitizer.get("failed"), "sanitizer.failed", findings) != 0:
            _add(findings, "sanitizer-detection", "sanitizer.failed is not 0")
        detection = sanitizer.get("detection")
        if _exact(detection, DETECTION_KEYS, "sanitizer.detection", findings):
            if detection.get("detected") is not True:
                _add(findings, "sanitizer-detection", "sanitizer detection is not true")

    # ci
    ci = receipt.get("ci")
    if _exact(ci, CI_KEYS, "ci", findings):
        if ci.get("local_only") is not True:
            _add(findings, "local-only", "ci.local_only is not true")
        preflight = ci.get("preflight")
        if _exact(preflight, CI_PREFLIGHT_KEYS, "ci.preflight", findings):
            if _int(preflight.get("failed"), "ci.preflight.failed", findings) != 0:
                _add(findings, "observations", "ci.preflight.failed is not 0")
        act = ci.get("act")
        if _exact(act, ACT_KEYS, "ci.act", findings):
            if act.get("listed") is not True or act.get("dry_run") is not True:
                _add(findings, "observations", "ci.act is not listed/dry-run")
        runs = ci.get("hosted_runs")
        if not isinstance(runs, list) or not runs:
            _add(findings, "hosted-purpose", "ci.hosted_runs is empty")
        else:
            for index, run in enumerate(runs):
                if not _exact(run, HOSTED_RUN_KEYS, "ci.hosted_runs[%d]" % index, findings):
                    continue
                if run.get("purpose") != "regression":
                    _add(findings, "hosted-purpose",
                         "ci.hosted_runs[%d].purpose is not regression" % index)
                if run.get("conclusion") != "success":
                    _add(findings, "hosted-purpose",
                         "ci.hosted_runs[%d].conclusion is not success" % index)
        cold = ci.get("cold_measurement")
        if isinstance(cold, dict) and cold.get("status") == "pending":
            _exact(cold, COLD_PENDING_KEYS, "ci.cold_measurement", findings)
        elif isinstance(cold, dict) and cold.get("status") == "measured":
            if _exact(cold, COLD_MEASURED_KEYS, "ci.cold_measurement", findings):
                limit = _int(cold.get("limit_seconds"),
                             "ci.cold_measurement.limit_seconds", findings)
                measured = cold.get("measured_seconds")
                if limit != COLD_LIMIT_SECONDS:
                    _add(findings, "cold-measurement", "cold limit is not 750")
                if not isinstance(measured, (int, float)) or isinstance(measured, bool):
                    _add(findings, "cold-measurement", "measured_seconds is not numeric")
                elif limit == COLD_LIMIT_SECONDS and measured > COLD_LIMIT_SECONDS:
                    _add(findings, "cold-measurement", "measured_seconds exceeds 750")
                if not isinstance(cold.get("head_sha"), str) or \
                        not HEX40.fullmatch(cold["head_sha"]):
                    _add(findings, "cold-measurement", "head_sha is not 40 hex")
                if "run_id" not in cold:
                    _add(findings, "cold-measurement", "run_id is missing")
        else:
            _add(findings, "cold-measurement", "cold_measurement status is not pending/measured")

    # claims
    claims = receipt.get("claims")
    if _exact(claims, CLAIMS_KEYS, "claims", findings):
        if _safe_path(claims.get("path"), "claims.path", findings) and \
                claims.get("path") != CLAIMS_PATH:
            _add(findings, "path-safety", "claims.path is not docs/claims/v14.md")
        _digest(claims.get("sha256"), "claims.sha256", findings)
        for key in ("profile_limits_corrected", "state_container_corrected",
                    "attempt12_corrected"):
            if claims.get(key) is not True:
                _add(findings, "observations", "claims.%s is not true" % key)

    # prior diagnostic
    prior = receipt.get("prior_diagnostic")
    if _exact(prior, PRIOR_KEYS, "prior_diagnostic", findings):
        if prior.get("path") != PRIOR_PATH:
            _add(findings, "prior-diagnostic-path",
                 "prior_diagnostic.path is not docs/evidence/phase17-attempt-12.json")
        if _safe_path(prior.get("path"), "prior_diagnostic.path", findings):
            pass
        if _digest(prior.get("sha256"), "prior_diagnostic.sha256", findings) and \
                prior["sha256"] != _file_sha(PRIOR_PATH):
            _add(findings, "prior-diagnostic-sha",
                 "prior_diagnostic.sha256 disagrees with the attempt-12 file")
        if prior.get("diagnostic") is not True:
            _add(findings, "prior-diagnostic-qualifying",
                 "prior_diagnostic.diagnostic is not true")
        if prior.get("qualifying") is not False:
            _add(findings, "prior-diagnostic-qualifying",
                 "prior_diagnostic.qualifying is not false")
        if _int(prior.get("guest_tick_cap"), "prior_diagnostic.guest_tick_cap",
                findings) != 2000000:
            _add(findings, "prior-diagnostic-qualifying",
                 "prior_diagnostic.guest_tick_cap is not 2000000")
        if _int(prior.get("wall_ms"), "prior_diagnostic.wall_ms", findings) != WALL_MS:
            _add(findings, "prior-diagnostic-qualifying",
                 "prior_diagnostic.wall_ms is not 30000")
        if _int(prior.get("completion_tick"), "prior_diagnostic.completion_tick",
                findings) != COMPLETION_TICK:
            _add(findings, "prior-diagnostic-qualifying",
                 "prior_diagnostic.completion_tick is not 1124127")

    # scans
    scans = receipt.get("scans")
    if _exact(scans, SCANS_KEYS, "scans", findings):
        for key in ("pii", "rights", "provenance"):
            if _int(scans.get(key), "scans.%s" % key, findings) != 0:
                _add(findings, "scans", "scans.%s is not 0" % key)

    # requirements
    requirements = receipt.get("requirements_completed")
    if not isinstance(requirements, list) or sorted(requirements) != sorted(REQUIREMENTS):
        _add(findings, "requirements",
             "requirements_completed is not exactly the four Phase 18 ids")

    # optional audit block (written at close)
    if "audit" in receipt:
        audit = receipt.get("audit")
        if _exact(audit, AUDIT_KEYS, "audit", findings):
            if not isinstance(audit.get("final_head"), str) or \
                    not HEX40.fullmatch(audit["final_head"]):
                _add(findings, "digest-format", "audit.final_head is not 40 hex")
            gate = audit.get("gate")
            if not isinstance(gate, dict) or gate.get("result") != "PASS" or \
                    type(gate.get("count")) is not int:
                _add(findings, "observations", "audit.gate is not a PASS with a count")
            receipt_block = audit.get("receipt")
            if not isinstance(receipt_block, dict) or \
                    receipt_block.get("result") != "pass":
                _add(findings, "observations", "audit.receipt is not pass")
            sealed = audit.get("sealed_hashes")
            if not isinstance(sealed, dict) or \
                    sealed.get("phase16_contract_sha256") != SEALED_P16_CONTRACT or \
                    sealed.get("phase16_run_binding_sha256") != SEALED_P16_RUN_BINDING or \
                    sealed.get("phase17_run_binding_sha256") != SEALED_P17_RUN_BINDING:
                _add(findings, "sealed-hash", "audit.sealed_hashes is not pinned")
            if type(audit.get("open_prs")) is not int or audit["open_prs"] < 0:
                _add(findings, "type-error", "audit.open_prs is not a count")
            if not isinstance(audit.get("main_status"), str) or not audit["main_status"]:
                _add(findings, "type-error", "audit.main_status is empty")

    return findings


def clean_receipt():
    """Build the clean synthetic receipt used by the selftest."""
    class_rows = []
    for class_id in sorted(CLASS_IDS):
        class_rows.append({
            "class": class_id,
            "control_id": "control:%s" % class_id,
            "observed": {
                "host_status": "timeout" if class_id == "deterministic-guest-tick-timeout"
                else "ok",
                "guest_verdict": "timeout" if class_id == "deterministic-guest-tick-timeout"
                else "fail",
                "stop_kind": "guest-bound" if class_id == "deterministic-guest-tick-timeout"
                else "unsupported",
            },
            "pass_eligible": False,
        })
    return {
        "schema": SCHEMA,
        "schema_version": SCHEMA_VERSION,
        "artifact": {
            "rom_sha256": ROM_SHA,
            "rom_bytes": 131072,
            "source_revision": "3f24c258" + "0" * 32,
            "source_sha256": "1" * 64,
            "ipl3_sha256": "2" * 64,
            "decoded_elf_sha256": ELF_SHA,
        },
        "toolchain": {
            "sdk_lock_path": SDK_LOCK_PATH,
            "sdk_lock_sha256": SDK_LOCK_SHA,
            "package_sha256": "3" * 64,
            "build_recipe": "n64.mk normal recipe with explicit N64_ROM_HEADER",
        },
        "profile": {
            "id": "ntsc-cart-4m-libdragon-fontfree-v1",
            "profile_sha256": PROFILE_SHA,
            "boot_policy_sha256": BOOT_POLICY_SHA,
        },
        "contract": {
            "path": CONTRACT_PATH,
            "sha256": _file_sha(CONTRACT_PATH),
            "target_ms": 50,
            "guest_tick_cap": LONGFORM_BOUND,
            "interactive_cap": INTERACTIVE_CAP,
            "long_cap": LONG_CAP,
            "sealed": {
                "phase16_contract_sha256": SEALED_P16_CONTRACT,
                "phase16_run_binding_sha256": SEALED_P16_RUN_BINDING,
                "phase17_run_binding_sha256": SEALED_P17_RUN_BINDING,
            },
        },
        "runner": {
            "runner_build_id": "t64-runner-v1-" + RUNNER_BUILD_SHA,
            "runner_build_sha256": RUNNER_BUILD_SHA,
            "runner_source_sha256": RUNNER_SOURCE_SHA,
            "core_build_id": "t64-build-v1-" + CORE_BUILD_SHA,
            "core_build_sha256": CORE_BUILD_SHA,
        },
        "invocation": {
            "command": "build/phase18/local/runner/t64-supervisor",
            "argv": [
                "build/phase18/local/runner/t64-supervisor",
                "--real-run-v1", "--qualifying-long-form", "--bound", "3125000",
            ],
            "mode_selectors": list(MODE_SELECTORS),
            "environment": {"T64_REAL_KEEP_WORKSET": "1"},
            "bound": LONGFORM_BOUND,
            "wall_ms": WALL_MS,
            "invocation_count": 1,
            "exit_code": 0,
        },
        "observations": {
            "host_status": "ok",
            "report_valid": True,
            "guest_verdict": "pass",
            "qualifying": True,
            "stop_kind": "break",
            "break_code": BREAK_CODE,
            "guest_bound": LONGFORM_BOUND,
            "guest_ticks": str(GUEST_TICKS),
            "retired": "1124020",
            "trace_lost": False,
            "completion_tick": str(COMPLETION_TICK),
            "completion_pc": "ffffffff8000e9a8",
            "completion_opcode": "000d000d",
            "transcript_sha256": TRANSCRIPT_SHA,
            "transcript_bytes": 23,
            "milestones": [
                {"name": "prepared-ipl3-entry"},
                {"name": "completion-break"},
            ],
        },
        "candidate_invocations": 2,
        "invocation_count_scope": "recorded-run",
        "preflight": {
            "path": PREFLIGHT_PATH,
            "sha256": _file_sha(PREFLIGHT_PATH),
            "host_status": "ok",
            "report_valid": True,
            "guest_verdict": "pass",
            "bound": LONGFORM_BOUND,
            "guest_ticks": GUEST_TICKS,
            "completion_tick": COMPLETION_TICK,
            "stop_kind": "break",
        },
        "case_inventory": {
            "path": INVENTORY_PATH,
            "sha256": _file_sha(INVENTORY_PATH),
            "classes": class_rows,
        },
        "continuity": {
            "before": {
                "path": BEFORE_PATH,
                "sha256": "4" * 64,
                "legacy_profiles": 29,
                "changed_old_profiles": 0,
                "comparison": {"differences": 0},
                "phase15_base": {"commit": PHASE15_BASE},
            },
            "after": {
                "path": AFTER_PATH,
                "sha256": "5" * 64,
                "legacy_profiles": 29,
                "changed_old_profiles": 0,
                "comparison": {"differences": 0},
                "phase15_base": {"commit": PHASE15_BASE},
            },
        },
        "sanitizer": {
            "t64_enable_phase17_local": True,
            "names": ["sanitizer.test.%02d" % index for index in range(13)],
            "count": 13,
            "c_flags": "-fsanitize=address,undefined -fno-sanitize-recover=all",
            "wall_seconds": 6.32,
            "failed": 0,
            "detection": {"detected": True},
        },
        "ci": {
            "local_only": True,
            "preflight": {"failed": 0},
            "act": {"listed": True, "dry_run": True},
            "hosted_runs": [
                {"run_id": 123456, "purpose": "regression", "conclusion": "success"},
            ],
            "cold_measurement": {"status": "pending"},
        },
        "claims": {
            "path": CLAIMS_PATH,
            "sha256": "6" * 64,
            "profile_limits_corrected": True,
            "state_container_corrected": True,
            "attempt12_corrected": True,
        },
        "prior_diagnostic": {
            "path": PRIOR_PATH,
            "sha256": _file_sha(PRIOR_PATH),
            "diagnostic": True,
            "qualifying": False,
            "guest_tick_cap": 2000000,
            "wall_ms": WALL_MS,
            "completion_tick": COMPLETION_TICK,
        },
        "scans": {"pii": 0, "rights": 0, "provenance": 0},
        "requirements_completed": list(REQUIREMENTS),
    }


def _seed_mutations():
    def unknown(receipt):
        receipt["stray_key"] = 1

    def short_digest(receipt):
        receipt["contract"]["sha256"] = "abc"

    def absolute_path(receipt):
        receipt["contract"]["path"] = "/etc/passwd"

    def parent_traversal(receipt):
        receipt["contract"]["path"] = "fixtures/../contract.json"

    def missing_class(receipt):
        receipt["case_inventory"]["classes"].pop()

    def duplicate_class(receipt):
        receipt["case_inventory"]["classes"].append(
            copy.deepcopy(receipt["case_inventory"]["classes"][0]))

    def pass_eligible(receipt):
        receipt["case_inventory"]["classes"][0]["pass_eligible"] = True

    def observed_pass(receipt):
        receipt["case_inventory"]["classes"][0]["observed"]["guest_verdict"] = "pass"

    def sweep_profiles(receipt):
        receipt["continuity"]["before"]["legacy_profiles"] = 28

    def sweep_differences(receipt):
        receipt["continuity"]["after"]["comparison"]["differences"] = 1

    def sanitizer_lane(receipt):
        receipt["sanitizer"]["t64_enable_phase17_local"] = False

    def sanitizer_detection(receipt):
        receipt["sanitizer"]["detection"]["detected"] = False

    def runner_build_id(receipt):
        receipt["runner"]["core_build_id"] = "t64-build-v1-" + "0" * 64

    def candidate_count(receipt):
        receipt["candidate_invocations"] = 1

    def invocation_scope(receipt):
        receipt["invocation_count_scope"] = "all-invocations"

    def invocation_count(receipt):
        receipt["invocation"]["invocation_count"] = 2

    def preflight_missing(receipt):
        del receipt["preflight"]

    def preflight_sha(receipt):
        receipt["preflight"]["sha256"] = "0" * 64

    def prior_path(receipt):
        receipt["prior_diagnostic"]["path"] = "docs/evidence/phase17-attempt-11.json"

    def prior_sha(receipt):
        receipt["prior_diagnostic"]["sha256"] = "0" * 64

    def prior_qualifying(receipt):
        receipt["prior_diagnostic"]["qualifying"] = True

    def hosted_purpose(receipt):
        receipt["ci"]["hosted_runs"][0]["purpose"] = "qualification"

    def local_only(receipt):
        receipt["ci"]["local_only"] = False

    def mode_selectors(receipt):
        receipt["invocation"]["mode_selectors"] = ["--real-run-v1"]

    def bound(receipt):
        receipt["invocation"]["bound"] = 600000

    def sealed_hash(receipt):
        receipt["contract"]["sealed"]["phase16_contract_sha256"] = "0" * 64

    def observation_verdict(receipt):
        receipt["observations"]["guest_verdict"] = "fail"

    def scan(receipt):
        receipt["scans"]["pii"] = 1

    def requirements(receipt):
        receipt["requirements_completed"] = ["EVID-01"]

    def u64_string(receipt):
        receipt["observations"]["guest_ticks"] = GUEST_TICKS

    def schema(receipt):
        receipt["schema"] = "t64.phase17-attempt"

    def missing_key(receipt):
        del receipt["runner"]

    def contract_sha(receipt):
        receipt["contract"]["sha256"] = "1" * 64

    def transcript_sha(receipt):
        receipt["observations"]["transcript_sha256"] = "0" * 64

    return [
        ("unknown-key", unknown, "unknown-key"),
        ("short-digest", short_digest, "digest-format"),
        ("absolute-path", absolute_path, "path-safety"),
        ("parent-traversal", parent_traversal, "path-safety"),
        ("missing-class", missing_class, "inventory-classes"),
        ("duplicate-class", duplicate_class, "inventory-classes"),
        ("pass-eligible-control", pass_eligible, "control-pass-verdict"),
        ("observed-pass-control", observed_pass, "control-pass-verdict"),
        ("sweep-28-profiles", sweep_profiles, "sweep-legacy-profiles"),
        ("sweep-one-difference", sweep_differences, "sweep-differences"),
        ("sanitizer-without-local", sanitizer_lane, "sanitizer-lane"),
        ("sanitizer-without-detection", sanitizer_detection, "sanitizer-detection"),
        ("runner-build-id", runner_build_id, "runner-build-id"),
        ("candidate-invocations-1", candidate_count, "candidate-invocations"),
        ("invocation-scope", invocation_scope, "invocation-scope"),
        ("invocation-count-2", invocation_count, "invocation-count"),
        ("preflight-missing", preflight_missing, "preflight-missing"),
        ("preflight-sha", preflight_sha, "preflight-sha"),
        ("prior-path", prior_path, "prior-diagnostic-path"),
        ("prior-sha", prior_sha, "prior-diagnostic-sha"),
        ("prior-qualifying", prior_qualifying, "prior-diagnostic-qualifying"),
        ("hosted-purpose", hosted_purpose, "hosted-purpose"),
        ("local-only-false", local_only, "local-only"),
        ("mode-selectors", mode_selectors, "mode-selectors"),
        ("bound-not-3125000", bound, "bound"),
        ("sealed-hash", sealed_hash, "sealed-hash"),
        ("observation-verdict", observation_verdict, "observations"),
        ("scan-count", scan, "scans"),
        ("requirements", requirements, "requirements"),
        ("u64-not-string", u64_string, "u64-string"),
        ("wrong-schema", schema, "schema"),
        ("missing-key", missing_key, "missing-key"),
        ("contract-sha", contract_sha, "contract-sha"),
        ("transcript-sha", transcript_sha, "observations"),
    ]


def selftest():
    failures = 0
    try:
        base = clean_receipt()
        rules = {rule for rule, _ in compare(copy.deepcopy(base))}
        ok = not rules
        print("receipt: seeded %-24s %s" % ("clean", "ok" if ok else
                                           "FAILED (rules: %s)" % ", ".join(sorted(rules))))
        if not ok:
            failures += 1
    except Refusal as error:
        print("receipt: selftest cannot read an authored input: %s" % error,
              file=sys.stderr)
        return 2

    for label, mutate, want in _seed_mutations():
        receipt = copy.deepcopy(base)
        mutate(receipt)
        rules = {rule for rule, _ in compare(receipt)}
        ok = want in rules
        print("receipt: seeded %-24s %s" % (label, "ok" if ok else
                                            "FAILED (rules: %s)" % ", ".join(sorted(rules))))
        if not ok:
            failures += 1

    # A duplicate key cannot exist in a dict; feed crafted JSON text.
    text = json.dumps(base)
    duplicate = text.replace('"schema_version": 1',
                             '"schema_version": 1, "schema_version": 2', 1)
    try:
        load_text(duplicate)
        ok = False
    except Refusal as error:
        ok = "duplicate-key" in str(error)
    print("receipt: seeded %-24s %s" % ("duplicate-key", "ok" if ok else "FAILED"))
    if not ok:
        failures += 1

    print("receipt: selftest cases=%d failures=%d" % (len(_seed_mutations()) + 2, failures))
    return 1 if failures else 0


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawTextHelpFormatter)
    parser.add_argument("receipt", nargs="?", help="a committed receipt path")
    parser.add_argument("--selftest", action="store_true",
                        help="run the seeded-defect cases")
    args = parser.parse_args(argv)

    if args.selftest:
        if args.receipt is not None:
            parser.error("--selftest takes no receipt")
        return selftest()
    if args.receipt is None:
        parser.error("supply --selftest or a receipt path")

    try:
        with open(args.receipt, "rb") as handle:
            raw = handle.read(1024 * 1024 + 1)
    except OSError as error:
        print("receipt: cannot read %s: %s" % (args.receipt, error), file=sys.stderr)
        return 2
    if len(raw) > 1024 * 1024:
        print("receipt: %s exceeds 1 MiB" % args.receipt, file=sys.stderr)
        return 2
    try:
        receipt = load_text(raw.decode("utf-8"))
        findings = compare(receipt)
    except Refusal as error:
        if str(error).startswith("duplicate-key"):
            print("receipt: duplicate-key %s" % str(error).split(" ", 1)[1])
            return 1
        print("receipt: error: %s" % error, file=sys.stderr)
        return 2
    except (UnicodeDecodeError, ValueError) as error:
        print("receipt: %s is not valid JSON: %s" % (args.receipt, error), file=sys.stderr)
        return 2

    for rule, detail in findings:
        print("receipt: %s %s" % (rule, detail))
    if findings:
        print("receipt: findings=%d" % len(findings))
        return 1
    print("receipt: ok")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
