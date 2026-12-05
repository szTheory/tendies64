# Phase 17 candidate run status

**Status: not passed.** The one authorized supervisor invocation stopped at
argument parsing before a guest process started. Guest progress is unobservable,
so this attempt establishes neither the expected boot path nor the output.

## Evidence

The full one-attempt record is [phase17-attempt.json](phase17-attempt.json).
The launch intent, canonical input, raw result, checker output, process
observation, and preflight log are retained under the ignored local
`build/phase17/attempt-01/` and `build/phase17/preflight-plan08/` directories.
The reviewed source and binaries, ROM, run binding, profile, boot policy,
expected output, and local rights closure match the committed Plan 07 review
receipt.

The supervisor returned exit code 2. It wrote a valid legacy `t64.result` v2
record with `outcome=harness-error`, `detail=usage`, `guest_stop=not-started`,
zero guest ticks, zero instructions, no milestones, and zero log bytes. The
reviewed `t64-result-check` accepted that v2 record. The required
`t64.real-run` v1 report, `run.meta`, and guest capture were not produced, so
the attempt's v1 host status is `invalid-report`; its guest verdict is
`not-observed`, progress is `null`, and first-failure data is unavailable.

The planned argv included both `--real` and `--real-run-v1`. The source parser
sets the real-mode flag for either option and rejects a duplicate mode at
`runner/t64_supervisor.c:788-800` and `:817-823`. Its usage-error path returns
before `real_phase17_supervise` and the child launch at `:3118-3137`. The raw
legacy result also contains a `bound_tick` of 530500; because it is a v2
prelaunch error record, it is not evidence that the requested 600000-tick
Phase 17 bound was applied to guest execution.

The candidate admission/refused-state check passed 208 checks with no failures
and no machine advance. The fixed input, ROM, binary and rights identities
were checked before the supervisor launch. The current-tree PII scan found
zero findings; rights and provenance scans passed. Preflight stopped at nine
history-only `P-PRIVATE-PATH` matches: eight in commit `4e17508` and one in
`7cfefdd`. These are old absolute workstation paths in summaries. There are no
credential, email, or ROM-payload findings in those matches. The paths are
absent from the current tree. The owner's scoped exception authorized this
single local attempt despite those historical matches.

## Next action

The one-attempt budget is consumed. Do not rerun the candidate. Plan 09 should
review this evidence and keep the boot and output requirements open. Any later
candidate run needs a separate owner decision after that review; this record
does not authorize a retry, publication, push, or hosted execution.
