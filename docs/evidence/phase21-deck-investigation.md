# Deck investigation — frame timing and controller polling

**Date:** 2026-12-11
**Input:** owner test of `v1.5.0-preview.1` on a Steam Deck, Game Mode, launched through ES-DE
with the bundled demo: ~3 FPS, no controller response, host runnable, ~1 CPU core, ES-DE stayed
up. The 37 retail cartridges were not used in this test.

## Frame timing

The host is not sleeping or mis-pacing. `t64h_pump_step` advances to
`min(ticks_from_ns(now - origin), tick + 65536)`; the 65,536-tick cap is `STEP_TICKS` in
`host/sdl/t64h_sdl.c`, and `SDL_Delay(1)` runs only when the guest has caught up with the wall
clock. The guest is far slower than real time, so it never catches up and the loop runs
flat out, one step at a time.

- 65,536 model RSP cycles at 62.5 MHz is about 1.05 ms of guest time.
- The measured Phase 17/18 baseline is about 0.09–0.12x real time on an M5 Pro; the Deck's CPU
  is slower, so the same guest work takes longer.
- The title produces a video packet at its own guest-tick interval; at the achieved tick rate,
  that is a few frames per second. The ~3 FPS is the emulator's throughput, not a timer bug.
- The window redraws only when the guest produces a frame (`shell->dirty`). There is no
  presentation decoupling or frame-skip path; the host renders the guest's frames as they
  arrive.

**Conclusion:** frame timing is throughput-bound. Fixing it means performance work on the
interpreter/advance path (the compatibility milestone), not changing the pump clock. A cheap
interim improvement is to decouple presentation (show the latest frame at a fixed display rate)
and add an FPS/ticks-per-second diagnostic; that does not make the demo's animation faster.

## Controller polling

Polling does continue while the demo is slow: `t64h_sdl_turn` calls `SDL_PollEvent` and
`t64h_sdl_sample_pad` (which calls `SDL_UpdateGamepads`) once per pump step, and a step is
bounded by `STEP_TICKS`, so a long guest run cannot block polling for more than one step.

The likely cause of "no controller response" is enumeration, not polling: the shell opens
`SDL_GetGamepads(&count)` and `SDL_OpenGamepad(ids[0])` **once at init** and has no
`SDL_EVENT_GAMEPAD_ADDED`/`SDL_EVENT_GAMEPAD_REMOVED` handling. If the Deck's controller is not
enumerated at that instant (Steam Input or ES-DE may present/hold it around launch), or if it
is disconnected and reconnected, `shell->pad` stays NULL and no input is ever read. The local
SDL smoke lane passes because its virtual gamepad exists at init.

**Conclusion:** add gamepad-added/removed handling (open the first available gamepad when it
appears, close on removal, log the name and count) and a startup/periodic diagnostic line
(pad count, pad name, input events, frames, ticks/s). That is a small, testable host fix.

## Preview.3 owner result (2026-12-11)

- ES-DE launch works; the expected square and background appear.
- The Xbox D-pad did not move the square. The host opened **Steam Deck Controller** and logged
  **0 input events**. SDL3 enumeration separately saw the wired **PowerA Xbox Series X
  Controller** as the second pad.
- The launcher passed `SDL_GAMECONTROLLER_IGNORE_DEVICES=0x28de/0x1205`, but the host still
  reported the built-in controller. The host opens the first gamepad and has no explicit
  selection.
- Representative diagnostic: `3.0 FPS, 2.92M ticks/s, 0 input events, pad Steam Deck
  Controller`. The demo used nearly one CPU core and was unresponsive; closing only the demo
  left ES-DE running.
- No private ROMs, paths or logs were copied into Git.

**Actions:** explicit pad enumeration and selection (`--list-pads`, `--pad`, `--pad-name`), a
repeatable two-pad/hot-plug/disconnect-reconnect test, a packaged-Linux-binary smoke, a fixed
guest-vs-presentation benchmark with the 2.92M ticks/s Deck baseline, and a compatibility
milestone whose first check is the first observable boot milestone in one owned retail title.

## Recommendation

1. **Now:** fix gamepad hot-plug and add the diagnostics; cut `v1.5.0-preview.2` so the owner
   can confirm controller input and report exact ticks/s and frame timing on the Deck.
2. **Compatibility milestone:** performance work and presentation decoupling; the demo's frame
   rate is a throughput limit, not a pacing defect.
3. **Rights:** the 37 retail cartridges remain owner-held and unused; no retail content was
   copied or committed. Any future use requires the rights decision before a build consumes it.
