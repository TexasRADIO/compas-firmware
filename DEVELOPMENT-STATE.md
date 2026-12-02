# Compás 1.4 persistent development

Goal: deliver a concrete offline review package with useful expressive
performance features, a playable real-bank emulator, source/build pins, test
evidence and a handover. No publication or physical installation in this goal.

Workspace: `.compas-expressive-20261202` under the Studio checkout.
Branch: `loudoun-hq/compas-expressive-20261202`.
Base: public main `71a671a`, following 1.3 release `c89ab66a`.
Initial foundation: `bc00801`. Consult git log for subsequent checkpoint pins.

## Completed, 2 December 2026

- Pure integer tightening/offset and flam-gap utility with sanitizer tests.
- Official Emscripten SDK installed at
  `/Volumes/Orange Base/Codex Storage/toolchains/emsdk`; use
  `COMPAS_WASM_LD=/Volumes/Orange Base/Codex Storage/toolchains/emsdk/upstream/bin/wasm-ld`.
- Deterministic ternary rhythm codec; exact size independent of density.
- CPS7 extension supports 128 edited hits across a show and sixteen Tighten
  values. Full insertion refusal is atomic; editing/removing existing entries
  works at capacity.
- Real store/board migration behind `COMPAS_CPS7`; existing default builds
  continue on CPS4/CPS6 until full feature integration.
- Byte-cut NOR tests: all 15,846 interrupted writes pass with stand-in bank
  (CPS4 migration) and real 727/Hanan bank (CPS6 migration). Includes old-sector
  preservation, timing recall, Kumbia recall and malformed-record fallback.
- `make test` passes after storage changes (log `build/expressive-tests.log`);
  ordinary audio and screens are unchanged because the flag remains opt-in.
- Real-bank standalone browser rebuilt using `tools/board-browser.py`; this is
  still the 1.3 behavior, not the promised 1.4 performance package.
- Active timing take is now separate from the saved pool. Recorded hits retain
  their measured phase; offset/flam/Tighten commands edit the take. SAVE
  preflights the merged pool before touching destination music. Recall,
  unsaved discard, copy, hit deletion and preset replacement are tested.
- Integer phase scheduler is wired behind `COMPAS_CPS7`: current/next-step
  look-ahead, 16 ms grace at 55% gain, main stroke retains its intended time.
  PLAY clamps an otherwise early first downbeat to start and omits an earlier
  grace. STOP clears the schedule. Pending song/rhythm changes suppress stale
  look-ahead; the next downbeat is treated as a new start.
- Exact trigger-frame tests with the real bank pass at 60/120/180 BPM, including
  negative offsets, 100% tightening, flam gaps, bar wrap and choke ordering.
- `sh tools/timing-audio-parity.sh` confirms identical full DMA output for all
  38 grooves with feature off, neutral take, and offset +24/Tighten 100.
- Latest `make test` passes. `sh tools/cps7-check.sh --real` now includes actual
  board tests for journal, active-take ownership and sample-accurate scheduling.
- Opt-in real-bank browser player now exposes sound/step, offset, Tighten, flam,
  hit toggle and lane recording. Build with `COMPAS_CPS7=1` plus the bank/linker
  variables. Tests: `node tests/expressive-browser.mjs` runs the real WASM/audio
  owner through v3 show export/import, timing-aware reorder, CRC and malformed
  load refusal. Previous players explicitly reject timing they cannot load.
- Portable `compas-show` v3 adds the 402-byte timing extension to the existing
  v2 song/rhythm arrays and CRC. v1/v2 imports remain supported. Individual C7R1
  and text exports refuse expressive takes instead of dropping them; use .cpshow.
- Local Chrome runtime tested: audio ready, lane 14, offset -24, Tighten 37,
  flam on, one edited hit; PLAY reached running/STOP label. Screenshot inspected
  at `build/compas-14-browser.png`. This is working browser UI, not yet physical
  knob integration. Last full `make test` remains green after portable changes.

## Current design

See `docs/CPS7-FORMAT.md`. Payload 3,815/3,840 bytes, 25 spare. Base3 packing
reclaims 384 bytes from sixteen C7R1 rhythm grids without restricting density.
Do not substitute sparse storage without a worst-case bound. The performance
pool is 128 entries per **show**, not per song. Existing 727 rack supports
16/32 steps; the arrangement supports 24/48 compound grids separately.

## Next work, in order

1. Finish physical-panel controls and bilingual labels. Active-take ownership,
   scheduling, browser controls and portable show import/export are implemented.
   Core commands: BOARD_TIGHTEN a=0..100; BOARD_HIT_OFFSET a=step,b=offset+48;
   BOARD_HIT_FLAM a=step,b=0/1 on the selected rack lane. BOARD_TIMING_FULL=13.
   `board_take_export` returns the current work take; `board_expression_export`
   returns saved timing only. Browser running-order changes remap timing keys
   and Tighten along with the musical slot.
2. Add exact tests for live cue cancellation, recording around loop wrap,
   enabling/disabling the layer mid-step, and malformed timing referring to
   deleted hits. Measure worst-case 60-event scheduling and runtime edits.
3. Extend the physical 727 page with explicit timing mode and stable four-column
   footer. Current browser supplemental labels are English; native EN/ES strings
   must fit, and browser copy should follow the same approved vocabulary.
4. Expand Editor semantic state (meter, pulse, lane, queued part) with versioned
   fields and exact adapter tests; preserve Editor 13 compatibility.
5. Build real-bank EN/ES review emulator; target build and deadline/RAM/stack
   measurements. External-clock follower stays a separate experiment until its
   transport policy is concretely tested; do not delay the useful review package
   for every proposal item.
6. Package source, pins, review controls, limitations, logs and handover. Mark
   persistent goal complete only when the package exists and has been verified.

## Reproduction

`make build/test-show-codec && build/test-show-codec`

`sh tools/cps7-check.sh` after stand-in generation; `sh tools/cps7-check.sh --real`
after `COMP_STUDIO=$PWD/release-inputs/studio COMP_HANAN=$PWD/release-inputs/hanan
python3 tools/board-browser.py` with the linker variable above.

No PNPM project exists in this isolated firmware repository; its actual gates
are Make, C sanitizer tests, Python and Node tests. The parent Studio checkout
contains unrelated work and must remain untouched.
