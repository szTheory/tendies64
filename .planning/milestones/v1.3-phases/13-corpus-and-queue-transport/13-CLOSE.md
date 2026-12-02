# Phase 13 close record

Hosted evidence of run 46799467617 (head 87b0a929a66e0b18fac51ae05f55553520ca1687, gate-linux and gate-macos both green) was read from the job logs; each id below is CLOSED only where that log shows it, and its id sits in requirements-completed of the SUMMARYs of plans 13-03, 13-05 and 13-13.

CLOSED: GATE-04 - hosted inventory selftest after the bounded rewrite: gate-macos 2 s and gate-linux 1 s against 61 s cold and 73 s warm (macOS) and 24 s and 14 s (Linux) before, controls=5 names=397 (gate preset) and controls=6 names=399 (asan preset) on both jobs, inventory PASS count=397; recorded as F-145 in docs/ci-reviews/LOG.md
CLOSED: UCODE-02 - hosted gate-linux (GNU 13.3.0, Linux-built pinned Binutils, cache hit) built the three microcodes (six segments) and passed repo.ucode-qualify and repo.ucode-build-controls against the same literal table of six sizes and SHA-256 digests that gate-macos (Apple clang 21) passes, so the text and data digests are equal on both hosts; the digests themselves are not printed in the hosted log, the equality is by the shared literal table
