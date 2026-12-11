# Roadmap: Tendies64 — v1.6 Retail Compatibility

**Goal:** One owner-held retail title reaches its first observable boot milestone under a
local-only retail profile, with an automated check and no private content in Git.

**Owner direction:** 2026-12-11. See `.planning/decisions/2026-12-11-v1.6-compatibility.md`.
Private ROMs, paths and logs stay out of Git and release assets.

## Phases

### Phase 22: Retail admission and first guest instruction

**Goal:** Recognize and admit a canonical retail `.z64` under a new local-only profile and
execute the first guest instruction of its IPL3.

**Requirements:** BOOT-10, BOOT-11

**Success Criteria:**
1. A canonical big-endian `.z64` is validated (size, header, CIC/boot variant, region) and
   admitted under a new local-only retail profile; malformed/truncated/wrong-region inputs are
   refused with state unchanged.
2. The ROM's own IPL3 is entered through an HLE boot path and the first guest instruction is
   executed and recorded (PC, opcode, guest tick) under a bounded run.
3. No protected PIF/IPL/firmware is distributed; no retail ROM, path or log is committed.
4. Synthetic `.z64` headers exercise admission and refusal without any retail content.

**Plans:** 4/5 plans executed

Plans:
**Wave 1**
- [x] 22-01-PLAN.md — Retail profile identity and tuple plumbing

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 22-02-PLAN.md — CIC identification and transactional retail admission

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 22-03-PLAN.md — Retail HLE IPL3 entry and synthetic fixture

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 22-04-PLAN.md — Local retail probe and sanitized JSON

**Wave 5** *(blocked on Wave 4 completion)*
- [ ] 22-05-PLAN.md — Environment-only launcher and ignored receipt

### Phase 23: First observable frame and local receipt

**Goal:** One owner-held title reaches the first observable VI frame; the automated check records
a sanitized local receipt.

**Requirements:** BOOT-12, PRIV-01

**Success Criteria:**
1. The owner-supplied title reaches the first VI frame under the retail profile and bounded run.
2. The local check takes `T64_RETAIL_ROM` from the environment and records the milestone, tick,
   title label and pass/fail in an ignored local receipt.
3. No ROM, private path, hash or raw log is committed or uploaded.

**Plans:** TBD

### Phase 24: 37-title sweep and compatibility report

**Goal:** Run the local check over the 37 owner-held titles and report sanitized outcomes.

**Requirements:** COMPAT-10

**Success Criteria:**
1. Each title is classified as reached milestone, stalled, or refused, with the milestone/tick
   and no private content.
2. The sanitized report is committed only if the owner approves; otherwise it stays local.
3. The compatibility limits are stated (one profile, software evidence, no hardware claim).

**Plans:** TBD

## Guardrails

- **G1** Keep the public ABI and existing profiles stable; the retail profile is additive.
- **G2** Scope claims to the exact retail profile and the first milestone; no broad compatibility.
- **G3** Rights and privacy: owner-held ROMs are local-only; no PIF/IPL/firmware distribution.
- **G4** Use the fixed benchmark (`scripts/bench-host.sh`) for any performance change.
- **G5** At most three phases; at most 12 initial and 15 total plans; four tasks/about 45 minutes.
- **G6** Expected boot milestones come from primary documentation/hand analysis, not the run.
- **G7** Audit provenance/rights before any retail input is used; keep the local receipt ignored.
- **G8** One short owner confirmation when the first-boot build is ready.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 22. Retail admission and first guest instruction | 4/5 | In Progress | - |
| 23. First observable frame and local receipt | 0/TBD | Not started | - |
| 24. 37-title sweep and compatibility report | 0/TBD | Not started | - |
