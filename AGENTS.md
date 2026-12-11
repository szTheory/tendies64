# Tendies64 project instructions

## Planning repository and privacy

`.planning/` is a **private git submodule** (`szTheory/tendies64-planning`), not
part of this public repository's tracked content. Clone with
`git clone --recurse-submodules`, or run `git submodule update --init` in an
existing checkout. The superproject sets `commit_docs: false`; commit planning
artifacts with `sh scripts/planning-commit.sh "message"`, which commits and
pushes inside the submodule and then updates the superproject pointer.

Never write owner-specific observations into tracked files — not in this
repository and not in `.planning`'s tracked files. That includes library
inventory or counts, ROM titles or paths, private logs, hashes of private
content, and personal machine details. Keep such material in
`.planning/local/` (ignored in both repositories) or outside the repository.
Tracked planning records may say only what a public evidence claim needs, such
as "owner-attested result" without counts or identifiers.

## Start here

Read `.planning/bootstrap/START-HERE.md`, `PROJECT-SEED.md` and
`EMULATOR-DNA.md` before OpenGSD initialization. Read `.planning/AUTONOMY.md`
for the owner's autonomous workflow and explicit stops. These are dated
research and policy inputs, not generated GSD project artifacts. Let the
installed `$gsd-new-project` workflow create and validate `.planning/PROJECT.md`,
`REQUIREMENTS.md`, `ROADMAP.md` and `STATE.md`.

The owner selected **Tendies64** as the working name for a Nintendo 64
emulator. Use it consistently. The name is not trademark clearance; do not
reopen the choice without materially new evidence.

## Product and engineering direction

- Aim for a high-quality, accurate, useful and performant N64 emulator. Keep
  the long-term goal ambitious and the first profile small enough to verify.
  A narrow first profile is delivery order, not the project's permanent limit.
- Identify Tendies64's concrete value beside mature existing N64 emulators.
  Historical reach and Switch-session data are context; they do not establish an
  unmet need or guarantee users will switch.
- Keep one canonical deterministic machine implementation separate from host
  clocks, files, physical input mapping, presentation, and durable storage.
  Define content/profile/input/time/output/lifecycle/error ownership and
  refused-operation effects before promising an API/ABI.
- Keep CPU, RSP, RDP, VI, audio, memory, PIF/boot and peripheral behavior
  observable at meaningful boundaries. Separate guest progress, guest time,
  raw video, raw audio and host presentation.
- Prefer a small, flat dependency tree. A small understandable copied helper
  can be better than a dependency if its provenance and maintenance owner are
  clear; add dependencies only for a concrete capability with justified
  lifetime and supply-chain cost.
- Treat ROMs, IPL/PIF/boot data, 64DD disks, saves, firmware, manuals, diagnostic
  assets and archive parsers as rights-bearing or untrusted inputs. Do not
  commit, use in public CI, or redistribute protected material without
  documented permission. A hash proves identity, not rights.
- Owner direction (2026-12-05): within an already approved local-only guest
  scope, make as many bounded candidate runs as needed without per-run
  authorization. If repeated prelaunch failures show the approach is stuck,
  stop, sanity-check the evidence, fan out a game plan, and continue with the
  recommended correction. This applies to local candidate runs, not rights,
  publication, physical-test, cost, destructive-action, or out-of-scope stops.
- Tie support statements to exact machine/region/boot/expansion/peripheral
  profiles, build identity and evidence tier. A boot, screenshot, test score,
  output hash, or agreement with another emulator alone does not establish
  broad compatibility or hardware accuracy.

## Autonomous GSD development

Use the OpenGSD runtime selected in `.planning/config.json`. Preserve both
runtime model mappings when the owner switches between Claude and Codex.
Resolve the model and effort together before dispatching each OpenGSD agent.
For ordinary Claude chat, project-local Claude settings take precedence over
the checked-in defaults.

Follow `.planning/AUTONOMY.md` for every phase and milestone. Discuss phases
must use decision-focused research fan-out and one synthesized, adversarially
checked recommendation. Routine reversible decisions, phase execution,
verification and roadmap maintenance proceed autonomously under the configured
GSD workflow. Preserve the policy's explicit rights, authority, physical,
publication and destructive-action stops.

For every CI or release (CD) run, apply the CI/CD efficiency and local-first
rule in `.planning/AUTONOMY.md` section 2: reproduce locally (including `act`
for Linux jobs) and run cheap consistency checks before waiting on hosted runs,
and take low-risk speed and cost wins without weakening evidence.

At every milestone close, keep the main branch green, triage open PRs, update
lessons and the rolling roadmap, and target a release from the exact tested
artifact when the selected license, visibility, rights, qualification and
release channel permit. Do not ask for routine approvals or repeat a question
already answered in project-owned records.

## Evidence and current-state rules

Distinguish owner decisions, hardware-document facts, code observations,
historical reports, measurements, inferences, recommendations and unknowns.
Verify mutable facts and active project state when they could change a decision.
An emulator source tree or planned test is not proof that its behavior passed.
Do not transfer another project's hardware assumptions, active blockers, test
rights, license or API as if they applied here.
