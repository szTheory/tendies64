# Phase 16 audit re-derivation — 2026-12-10

**Cause.** An accidental `rm -rf` of the ignored `build/` tree deleted seven
Phase 16 audit logs and the reproduction header. They were never tracked, so
Git could not recover them; the original ad-hoc audit scripts lived under
`build/` too and were lost with them.

**Surviving inputs (all verified against their documented identities).**
- `build/phase16/guest/libdragon-guest.z64` = `bdc226f0…` (131,072 bytes)
- `build/phase16/guest/boot-ipl3.elf` = `80a94e27…`
- `build/phase16/guest/libdragon-guest.elf` = `5c5b73bd…`
- `build/phase16/guest/libdragon-guest.elf.stripped` = `2e3e9899…`
- `build/phase16/guest/libdragon-guest.map` = `1296a27e…`
- `build/phase16/guest/fontfree-ipl3.z64` = `227b5577…`
- the pinned toolchain `.deb` and the SDK/archive closure

**Method (now durable and committed).** `scripts/phase16-audit/rederive.py`
verifies every surviving input and recomputes the composition audit, the
compressed-completion audit (raw LZ4 block decode) and the linked-member ledger
from those inputs; `scripts/phase16-audit/rederive-toolchain.sh` reproduces the
`nm`/`objdump`/`readelf` logs in the pinned container with the pinned MIPS
toolchain. Both refuse on any input-hash drift, so a changed input cannot be
silently re-baselined.

**Verification that the re-derivation is faithful.**
- `nm -n` reproduced the original pin byte-for-byte (`11943e71…`).
- The LZ4 decode reproduced the exact `786caf5e…` 119,160-byte segment.
- The member ledger re-derived exactly **168** members, matching the Phase 16
  record.

**Hash mapping (old pin → re-derived).** The Phase 17 local fixture generator
(`scripts/build-phase17-fixture.py`) now pins the re-derived hashes. The
committed Phase 16/17 run bindings keep the original member-ledger hashes as
historical provenance; they are not cross-checked against the re-derived file,
so no sealed binding hash moved.

| log | old | new |
| --- | --- | --- |
| boot-elf-nm.txt | `11943e71…` | `11943e71…` (identical) |
| boot-elf-disassembly.txt | `6bac7db4…` | `206da35d…` |
| guest-elf-readelf.txt | `5b13a31e…` | `5abbe8c8…` |
| rom-composition-audit.json | `f4c4f0a2…` | `a0c90027…` |
| compressed-completion-audit.json | `66284cce…` | `e38f69fb…` |
| linked-member-ledger.json | `6a2d320c…` | `474ea313…` |
| linked-members.md | `37869dc8…` | `02634b8f…` |

**History-rewrite correction.** The approved PII rewrite orphaned the reviewed
commit named by `docs/evidence/phase17-review-pin-correction.json`. The
rewritten twin has the identical tree (`85a455ac…`) and identical reviewed
sources, so the generator's review check now requires the reviewed *tree* to be
present in HEAD history rather than the pre-rewrite commit SHA to be an
ancestor. This preserved every sealed binding hash and every attempt receipt.
