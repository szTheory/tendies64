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

## Independent offline reproduction

The custom header and guest ROM were rebuilt in a separate ignored stage with the cached `linux/amd64` image ID `sha256:7d95db24dde3481619581f7e0b06b1aaa57d1aab2cf0e1da0521c5309a308212`, `--pull=never`, `--network=none`, a read-only container root, and read-only verified input mounts. The staged source inventory rechecked 336 approved source identities and all 342 staged locked files before building. Only the source-derived font-free loader was overlaid. The project-owned one-byte `ipl3.h` was used only to compile the packager; the final ROM was built with the guarded `N64_ROM_HEADER` pointing at the custom header below.

The ignored full staging driver had stale assumptions from before Plan 03's recorded fixes. Its task-local copy (SHA-256 `f7a22d760857b32c1510a73625285d37995899e4dc931c9983a059dce61f8ea8`) omitted the old `LDFLAGS=-t` override, built `n64tool` through the pinned SDK Tools Makefile and checked the resulting dependency file at its actual path. That copy stopped at an obsolete assertion expecting one dry-run packager command; the pinned makefile emits three conditional branches. I then ran the unchanged, already-corrected Plan 03 package driver (SHA-256 `7805e8092cb5387f0a96b3440849803267497c040f35fff6782d89df157991de`). Its three-branch check passed, the guarded packager used the custom header exactly once, and the offline container exited 0. The original staging driver, original build logs, and first candidate result were not modified. Failed intermediate stages and disposable controls were removed after the successful reproduction; only the final local stage and measured outputs remain.

All reproduced boot, guest, map, ELF, symbols, and ROM bytes match the original build. The package-level composition also matches the pre-run binding:

| Reproduced artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| Source-derived staged loader | 11,217 | `9bbb77bf6d978a13c3f0b169968e259ae87b478c350bbd854f0275c5286c0552` |
| Custom font-free header | 5,584 | `227b557741d3c958ffb5918602d90490dc0b3dba990b3d9cc4bf48f9b0239ee9` |
| Boot ELF / map | 11,176 / 7,276 | `80a94e273ea5561309cbee6c0554dd57fdb42517857cb32c8791f7259dc68f15` / `991cfa9aeb033d83d526637aceb67cbf9bf7e151faee456706c9897996d0d483` |
| Packaged header prefix | 5,584 | `c60c55adba794918e7a787016cdd197b3b0794b4de1000869a6ae3b75be1f93f` |
| Embedded IPL3 payload at ROM offset 64 | 5,520 | `9d1321cfa543df2b4979f7129340dd45ae28a836b8ea3b934c41f5990a173631` |
| Unstripped guest ELF / map | 520,600 / 481,692 | `5c5b73bda02f540d3c074f6d3352ea8d4bde327836ac24d7a16c432c4fcb9cc1` / `1296a27ea6bec1c2f699ff7093e39136db7dbadc2f9b59282b34cf8df8cd5cb0` |
| Stripped guest ELF / symbols | 79,416 / 32,014 | `2e3e989912ece003292b2829c2758a7fba6b253f6d7d65a6b17464d876e542c1` / `c43a2accf42f38fb19fa453caacedf75ba2bf39be540d106a6c6eeab884694da` |
| Canonical z64 ROM | 131,072 | `bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979` |

On disposable copies, a second exclusive attempt-directory create returned `EEXIST`; changing the canonical result's bound-tick value changed its SHA-256 from `cfd99ff6440e0ada3b6772da350fdbeed561a20ec77f36fa78830bb6b8763e74` to `7e97b4bea6b074353af1cb15b22e90a6addd37ebf58410306c782350e48a9bde` while the original remained unchanged and valid. Contract-level eligibility controls also confirmed that absence of the declared boot/loader path, exact independent output, or observed completion each makes a guest pass ineligible. These are custody and contract controls only; they do not add a guest observation or claim a pass.

The result-v2 checker still accepts the original refusal. The pre-phase frozen-surface diff is clean, and the phase-local manifest, rights, provenance, and PII gates pass. Generated ROM/ELF/map files and all raw run data remain ignored local-only evidence; the candidate remains unregistered and has no runtime profile.

## Handoff

The next approved work must address candidate admission at the exact fixture identity boundary while retaining this original result and its producer binaries. Phase 17 needs the original ROM, custom header, ELF/map, native supervisor/runner/checker, binding, and raw result as local evidence; it must not replace or overwrite this first attempt. This observation applies only to the exact local artifact and supervisor build. It does not establish broad compatibility, hardware accuracy, real-time behavior, or a cold boot.
