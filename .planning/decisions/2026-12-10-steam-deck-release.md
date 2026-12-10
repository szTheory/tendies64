# Owner direction — 2026-12-10: Steam Deck prereleases

## Decision

The owner wants early public GitHub **prereleases** of Tendies64, starting as soon as the
current host can be installed on a Steam Deck:

- Ship a **Linux x86_64** build, a **SHA-256 checksum**, and the supported startup command.
- If the standalone host is available first, publish it with a command usable from **ES-DE**.
- Add **libretro** packaging when ready.
- Keep releases **frequent**.
- The owner will test their own N64 games on the Deck and report where they boot, stall or
  reach gameplay.

## Chosen path: demo now, compatibility next

The current `t64h_sdl --rom PATH` host admits **only exact canonical fixtures** through
`t64_machine_admit_rom`; it is a title-fixture shell, not a general N64 emulator. It has no
install rule, links a system SDL3, and is built only by a local lane.

The owner chose to:

1. Ship a Steam Deck-installable **developer preview** of the current title-fixture host now,
   labelled explicitly as **not running commercial games**; then
2. Plan the general ROM admission and boot/compatibility milestone that makes the owner's
   games run, and cut the first **useful** prerelease when a game boots.

## Recorded constraints

- Owner-held games may be tested locally. No protected IPL/PIF/firmware or commercial ROM
  content is redistributed. The general boot path must be HLE-boot or user-supplied-IPL.
- A prerelease artifact must pass the rights, PII, provenance, test and CI gates before it is
  published. It must not claim game compatibility, hardware accuracy or broad support.
- The demo release may include the repository-authored title fixture only if its rights and
  provenance are recorded in the artifact manifest.
- The SDL3 runtime dependency strategy (bundle with notice, static link, or Flatpak runtime)
  needs a provenance/rights audit before the first artifact.
- The release channel is now GitHub prereleases. Prerelease tags/releases are authorized;
  stable tags and releases remain owner-gated.

## Effect on the current milestone

Phase 18 (v1.4 qualification and claim boundaries) is **paused at 8/15 plans**, all committed,
on owner direction. Resume with `/gsd-autonomous --from 18` when the demo work is done.

## Release cadence (owner clarification, 2026-12-10)

The owner wants a **consistent cadence**: release to GitHub at the **end of every milestone**,
after the milestone is audited, completed and cleaned up and main is green. The release is cut
from the exact tested artifact, with its checksum and the milestone's claim/limits. This is the
default close step for every milestone, not a one-off for v1.5. A milestone that produces no
shippable artifact (for example, a local-only evidence milestone) records why no release was
cut; it does not skip the question silently. Additional prereleases are allowed mid-milestone
when an installable artifact is ready, but the milestone close is the guaranteed cadence.


## Next milestones

- **v1.5 Steam Deck Developer Preview** — Linux x86_64 title-fixture host artifact, checksum,
  launch command, ES-DE command, prerelease workflow and the first public prerelease.
- **v1.6 General Game Compatibility** — arbitrary ROM admission and the boot/RDP/VI/audio/
  input/save path needed for the owner's games, with the first useful prerelease.
