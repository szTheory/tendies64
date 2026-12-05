# Phase 16 First Guest Attempt

This record captures the first bounded submission of the sealed, local-only libdragon ROM to the unchanged production supervisor. The supervisor refused the ROM at exact fixture identity before input snapshot or runner launch; this is a prelaunch harness refusal, not a guest boot failure or pass.

## Reviewed inputs and pre-use control

The independent Wave 3 review passed with no open blockers on Plan 03 commit `d3ef69e2a39dbce9e9b7278194e11047c1191457` and tree `1939adcb32a2f5a019ddc7d42dfc74ba6adafe2b`. The phase-local manifest SHA-256 is `7163ac97f7972fc270d960d9b2d76bd3a99f86ee9e2c409e11c9b51747b5ace8`; the run-binding SHA-256 is `c855ddb236b3a3fefb890fa5bfc3c0934c62cc76dd43f5b8d9e6205f07c70b96`. The bound boot route is the source-derived font-free header and IPL3 payload. Stock/default boot inputs and the excluded adapted boot font were not used.

Before the one-shot attempt, the existing `registered-hello-entry-control` passed through the same production `--real` supervisor path. It returned `pass` / `positive-match`, exited 0, matched the independent 30-byte transcript SHA-256 `86594505bea53c9843f9eaf07e4cf0121cbe0055670324674fd8385c88ffd18e`, and stopped at guest tick `530438` under the `530500` tick cap and 30-second wall bound. This confirms the existing registered harness entry only; it does not claim that the candidate boot path ran.

## One-shot candidate result

The candidate is a 131072-byte regular z64 ROM with SHA-256 `bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979`. Its independently bound guest output expectation is `tendies64 libdragon 21\n` (23 bytes; SHA-256 `96d7cb0584792a14719128b35d2ce224367d1ad6c395daf21d9c2a6a88a18563`). The single production invocation used a 600000 guest-tick cap and 30000 ms host watchdog:

```text
build/phase16/native/runner/t64-supervisor --real --result build/phase16/first-attempt/result.json --meta build/phase16/first-attempt/run.meta --work-dir build/phase16/first-attempt --wall-ms 30000 --bound 600000 --fixture build/phase16/guest/libdragon-guest.z64 --input build/phase16/empty.input.json --capture-out build/phase16/first-attempt/guest.log
```

The supervisor exited 1. The unchanged result checker accepted the original 529-byte result-v2 file; its SHA-256 is `cfd99ff6440e0ada3b6772da350fdbeed561a20ec77f36fa78830bb6b8763e74`. The result says `harness-error` / `refusal`, guest stop `refused`, guest tick `0`, instruction count `0`, and zero log bytes. Build, fixture, input, profile, boot, state, source, and log identity fields are null. `run.meta` and `guest.log` were not produced; supervisor stdout and stderr were empty. The process status and every present or absent capture were recorded and hashed before result classification in the private ignored attempt directory.

The first reached gate was exact fixture identity: the supervisor accepted the candidate as a regular file within its 64 MiB size limit, read and hashed it, then found no exact size-and-digest entry in the compiled real-fixture table. Input snapshot and sibling runner launch were not reached. Consequently, no IPL3 entry, loader handoff, guest output, or completion BREAK was observed. The source and binding still separately establish the authored guest expectation and custom boot composition; they do not convert this refusal into runtime evidence.

The portable machine-readable receipt is [phase16-first-attempt.json](phase16-first-attempt.json). Raw result, status, intent, stdout/stderr, and capture-hash manifest remain local under ignored `build/phase16/first-attempt`; the ROM, header, ELF, map, and verified producer binaries also remain local-only. No guest attempt was repeated.

## Handoff

The next approved work must address candidate admission at the exact fixture identity boundary while retaining this original result and its producer binaries. Phase 17 needs the original ROM, custom header, ELF/map, native supervisor/runner/checker, binding, and raw result as local evidence; it must not replace or overwrite this first attempt. This observation applies only to the exact local artifact and supervisor build. It does not establish broad compatibility, hardware accuracy, real-time behavior, or a cold boot.
