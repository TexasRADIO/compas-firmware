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
- Real-bank standalone browser uses `tools/board-browser.py`; the default is
  still 1.3 behavior, while the opt-in build now runs the timing work below.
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
- `9a8bc2c`: portable v3 and browser take controls committed.
- `8d98702`: native timing mode and bilingual screen committed. SEQ cycles
  pads / steps / timing. K1 sound, K2 step, K3 offset, K4 Tighten; keys select,
  SCL toggles flam. `Panel` remains 20 bytes (step uses its former padding).
  The browser snapshot appends an explicitly marked CPT1 extension, preserving
  all existing view offsets. Real-bank tests caught and fixed key-presentation
  and test-helper assumptions about snapshot length; all four affected tests
  pass after correction, as do the existing stand-in key tests.
- Real CPS7 sanitizer suite includes the panel flow. Both rendered timing
  pages tested by `node tests/expressive-screen.mjs`; 32 playhead positions,
  bar wrap and STOP clear the old pointer. Native pages and portable v3 checks
  pass. Latest baseline `make test` passes: 56 EN/ES golden states and 42 stage
  states unchanged. New control guide: `docs/EXPRESSIVE-CONTROLS.md`.
- First official native compile succeeds using Docker/JieLi. Initial app
  570,724 bytes, 6,524 free; static RAM 26,524 excluding / 188,764 including
  the unchanged 162,240-byte effects pool. Conservative stack bound: foreground
  2,704 + audio including IRQ entry 436 = 3,140 of 7,936 bytes. These are
  PRELIMINARY, before the final title and playhead optimisation; rebuild final
  EN/ES and recalculate. Logs: `build/expressive-stack-en.json`,
  `build/expressive-size-en-initial.json`, `build/board/link.log`.
- Added ordinary CPS7 virtual-journal stress fixture: all 128 entries, all
  fifteen lanes, alternating early/late flams, 180 BPM, FEEL 100, four layers.
  `tests/board-timing-native-fixture.c` writes ONLY a local emulator file.
- New `tools/board-expressive-emu.py` uses pinned generic fm1-live 0.5.1.
  Initial harness mistakenly suppressed scripted inputs; its rejected receipt
  is retained at `build/native-initial-maximum/`. Corrected run confirmed the
  full workload, audio 1,802.33 us / no misses, but R1 failed at 13.776 ms.
- Fixed the actual cost: the 727 playhead repainted the entire 240x17 strip on
  every step. It now repaints old/new cells, or the grid at a bar wrap. Whole
  state/label changes retain a full repaint. The subsequent confirmed EN run
  `build/native-partial-loop-maximum/receipt.json` passes: IRQ 1,766.08 us,
  zero misses/late/clips/sheds; R1 compute 3.036 / transfer 10.283 / complete
  11.969 ms, 5,290 px; R2 complete 28.774 ms; R3 complete 105.343 ms. R1 margin
  is narrow: Spanish and live-edit runs MUST pass before packaging. Not physical.

## Current design

See `docs/CPS7-FORMAT.md`. Payload 3,815/3,840 bytes, 25 spare. Base3 packing
reclaims 384 bytes from sixteen C7R1 rhythm grids without restricting density.
Do not substitute sparse storage without a worst-case bound. The performance
pool is 128 entries per **show**, not per song. Existing 727 rack supports
16/32 steps; the arrangement supports 24/48 compound grids separately.

## Next work, in order

1. Finish target qualification and edge cases. Native panel controls, bilingual
   screen, active-take ownership, browser controls and portable shows now work.
   Core commands: BOARD_TIGHTEN a=0..100; BOARD_HIT_OFFSET a=step,b=offset+48;
   BOARD_HIT_FLAM a=step,b=0/1 on the selected rack lane. BOARD_TIMING_FULL=13.
   `board_take_export` returns the current work take; `board_expression_export`
   returns saved timing only. Browser running-order changes remap timing keys
   and Tighten along with the musical slot.
2. Add exact tests for live cue cancellation, recording around loop wrap,
   enabling/disabling the layer mid-step, and malformed timing referring to
   deleted hits. Measure worst-case 60-event scheduling and runtime edits.
3. Translate supplemental browser timing copy; native EN/ES strings fit. Review
   capacity/error messaging. The native timing page is already implemented.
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

## Native tool locations and first reproduction

JieLi: `/Volumes/Orange Base/Codex Working Cache/tmp/jieli-pi32v2-20261115`.
Docker: `/Users/loudounhq/.docker/bin/docker` (socket access requires escalation).
BSP and both banks: this repo's `release-inputs/{felucca,studio,hanan}`.
Generic native emulator (not a BB1 firmware input):
`/Volumes/Orange Base/Codex Working Cache/tmp/big-beat-build953-bench-20261201/downloads/fm1-emu-0.5.1/fm1-emu-0.5.1-macos-arm64/fm1-live`.
SHA256 `58e4d6b12d70d4e3f8a3cb692fc86939899ff125570cc4b6f296a4732242f56e`.
Historic scripts pin an older unavailable executable; do not simply remove
their checks. The new expressive script explicitly pins the available binary.

Native build: set COMP_JIELI, COMP_BSP, COMP_STUDIO, COMP_HANAN, plus
`COMP_USB=1 COMP_EMU_STORE=1 COMP_RELEASE=1 COMPAS_CPS7=1 COMPAS_LANG_DEFAULT=0`
and run `sh tools/board-target.sh`. Change language to 1 after retaining EN
ELF/XIP/map/sections/disassembly/link.log/receipts in an isolated output folder.

Fixture compiler: `cc -std=c11 -O1 -g -Wall -Wextra -Werror -Wno-sign-compare
-DCOMPAS_BOARD -DCOMPAS_CPS7 -DCOMPAS_EMU_STORE -DCOMPAS_UNIT_STORE -DCOMPAS_HANAN
-Iboard -Isrc -Ibuild/board -Ibuild tests/board-timing-native-fixture.c
src/engine.c board/board.c board/panel.c board/piano.c board/store.c
build/board/browser-bank.c -o build/timing-native-fixture`.
Run it with `build/timing-native-flash.bin` as the sole argument.

Then `python3 tools/board-expressive-emu.py EMULATOR --case maximum --out NEW_DIR`.
Other cases: `dry`, `edit`. Receipt validates the actual owner state before
accepting timing, keeps virtual flash unchanged, and fails on audio or display
budget violations. Do not reuse an output directory. Only maximum EN is run
on the playhead fix so far. The latest browser and native images are not yet
the final packaged source pin.
