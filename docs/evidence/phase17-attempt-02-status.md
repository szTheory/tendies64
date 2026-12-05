# Phase 17 attempt 02 status

**Status: not passed.** The one corrected local invocation exited 2 during supervisor argument validation. No child or guest was launched, and no boot, output, completion, or guest-tick observation exists.

## Evidence

The portable receipt is [phase17-attempt-02.json](phase17-attempt-02.json). Local intent, canonical input, strict result, checker output, process observation, and empty supervisor streams remain under ignored `build/phase17/attempt-02/`. The supervisor exited 2. Its `t64.real-run` v1 refusal report is structurally accepted by the reviewed `t64-result-check`; it records host status `refused`, guest verdict `not-observed`, zero ticks, zero retirements, no milestones, and no captured output. `run.meta` and the guest capture are absent.

Source inspection identifies the command defect: the argv omitted required `--fixture-id` and `--fixture-sha256`, and included `--capture-out`, which Phase 17 v1 argument validation rejects. The parser writes the refusal record and returns before `real_phase17_supervise` can fork the runner child. The complete argv and source locations are in the receipt.

The prior attempt 01 record remains unchanged. Current-tree PII, rights, provenance, executable, ROM, binding, and candidate-free admission checks passed. The nine historical private-path matches are still the same workstation links in old summaries; no credentials, email, or ROM payload were found. No history was rewritten.

## Next action

Plan 11 independently reviews attempt 02 and keeps Phase 17 blocked because no guest progress occurred. The owner's one additional local invocation is consumed; any further candidate run needs a new owner decision. Phase 18 remains gated.
