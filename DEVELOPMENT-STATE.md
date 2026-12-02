# Compás 1.4 persistent development

Goal: deliver a concrete offline review package with useful expressive
performance features, a playable real-bank emulator, source/build pins, test
evidence and a handover. No publication or physical installation in this goal.

Workspace: `.compas-expressive-20261202` under the Studio checkout.
Branch: `loudoun-hq/compas-expressive-20261202`.
Base: public main `71a671a`, following 1.3 release `c89ab66a`.
Initial foundation: `bc00801`. Consult git log for subsequent checkpoint pins.

## Shared-foundation review checkpoint, 2 December 2026

Joe subsequently authorized all applicable F01–F17 fixes. Native code pin is
`0746f9e8377cc7b6393e4185714e062b3646613f`; later commits contain test-harness,
documentation and delivery changes. Read `docs/FOUNDATION-APPLICABILITY.md` for
all seventeen dispositions and primary-source pins. `board/lcd.c` is the exact
Felucca v1.8.4 overlay; the existing BSP remains pinned.

Both real-bank language builds pass maximum, dry, live-edit and repeated DRIVE
sweep native runs, nine virtual USB cases and eight journal runs (four per chip).
EN app 572,608 / 4,640 free; ES 572,604 / 4,644 free. RAM outside effects pool
26,572 bytes; pool 162,240 bytes; linked foreground 2,740 + IRQ 436 = 3,176.
Peak IRQ 1,870.167 µs / 2,901.333 deadline, zero misses/late/clips/shedding.
R1 max complete 10.846 ms, R2 28.429 ms, R3 118.630 ms; foreground pass 19.942 ms.
The last two margins remain narrow. Evidence: `build/foundation-qualified-*`.

The first live-edit run exceeded R3 at 120.742 ms. Diagnostic tracing identified
the full 727 step-page redraw (57,600 pixels, no duplicate transfer). Allowing
short end-of-region stripes to share a pass fixed it without raising SPI or
relaxing either budget. The rejected and diagnostic receipts remain in the
review package; bulky superseded scratch output can be disposed of.

Full baseline tests, 56 EN/ES golden states, 42 stage states, all 38 grooves'
neutral DMA parity, real-bank pixel comparisons, seventeen real-bank browser
checks and 15,846 simulated NOR cut points pass. Protected-journal SAVE stays
session-only and exportable. Unknown formats and rejected candidates are not
erased. Existing browser Editor scope/transaction wire forms remain supported.

Docker temporarily failed due to the Mac's internal disk filling. Joe authorized
cleanup, then clarified that old build copies should be disposed of on Orange
Base too, retaining latest working builds and one archive per released version.
The cleanup audit/receipts are separate from product source and preserve unique
source/research, toolchains, recovery inputs and active work. No hardware access,
FWSC packaging, publication or new release tag occurred in this pass.

Delivery: `Compas-1.4-Foundation-Review-20261202`, generated with
`tools/expressive-package.py --foundation` after the documentation commit.
Exact final source/archive hashes belong to its manifest and SHA256SUMS.

## Earlier expressive review checkpoint, 2 December 2026

Native code is pinned at `4543fbf9976288f9d996a765c9d2cddbb53f7ba0`.
Both languages pass dry, maximum-load and live-edit strict emulator runs plus
seven virtual USB cases each. Evidence is under `build/native-qualified-*`.
English app: 571,624 bytes, 5,624 free. Spanish: 571,620 bytes, 5,628 free.
Static RAM outside the pool: 26,556 bytes. Effects pool: 162,240 bytes.
Linked foreground + audio/IRQ stack: 2,736 + 436 = 3,172 bytes.

Across both languages: peak audio IRQ 1,797.458 µs (deadline 2,901.333 µs),
zero missed/late callbacks, clipping or safety shedding. R1 maximum compute
3.644 ms, complete 11.021 ms, 4,502 pixels; R2 complete 28.632 ms;
R3 complete 118.781 ms. Columns are independent maxima, not additive.
The R3 margin is narrow and remains a mandatory gate for subsequent changes.

Latest real-bank twelve-script board suite, three expressive browser/screen/
conductor checks, full `make test`, CPS7 byte-cut tests, 38-groove digital
audio parity and real-bank bilingual pixel parity pass. Listening examples
and the review players use the same final WASM. The packaging tool binds
all artifacts and retains rejected development measurements separately.

Delivery: `Compas-1.4-Offline-Review-20261202`, produced by
`tools/expressive-package.py` after the final documentation commit. Read
`docs/REVIEW-1.4-HANDOVER.md` for scope, controls and reproduction. The final
archive/manifest supplies the exact documentation and packaging commit.
No physical install, publication, tag or installable FWSC is part of this goal.

## Development chronology (earlier checkpoints below are superseded)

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

### Qualification continuation, 2 December (uncommitted work after 105cb25)

- Live timing edits now repaint affected cells/footer columns, including the
  first-row highlight and flam hint. Full redraw batches three stripes with a
  13.33 ms pre-last-stripe limit; actual observed passes remain under 20 ms.
- Integer glyph row writes avoid repeated per-pixel address calculation. Real
  bank feature-off/on comparison finds the existing screens unchanged except
  the intentional SEQ TIMING hint at x4..231/y155..163 on the step page. New
  `tools/expressive-pixel-parity.py` masks only that box and never alters golden
  files. `make test` passes 56 EN + 56 ES golden/42 stage screens on its baseline.
- Bilingual supplementary browser controls and EN/ES standalone entry points
  exist. Actual Chrome: audio ready, offset -24, Tighten37, flam, PLAY/STOP and
  Spanish live switch tested. Spanish-default boot also checked. Captures in
  build/compas-14-browser-es-{final,boot,controls}.png. Browser closed afterward.
- Engine-owned 18-byte conductor schema: meter/unit/pulse, current/queued part,
  lane/bar/step, Energy, score/study IDs. Tests cover all 66 grooves/scores.
  Opt-in USB Editor14 adds read-only scope0x13; legacy13 remains 42 bytes. New
  63-byte snapshot CRC/packing, stale-revision/local-edit conflict and reconnect
  tests pass. Protocol limits documented in docs/EDITOR-14-SEMANTICS.md.
- Full real-bank CPS7 sanitizer suite and twelve board Node scripts pass.
  Added loop-wrap capture, layer off/on, early/late cue cancellation, committed
  cue suppression and malformed timing/deleted hit atomicity. Neutral DMA
  parity across all38 grooves passes. Listening tool generates four authored
  eight-second examples and v3 shows (loose/half-tight/grid/loose-flams).
- Mac disk filled; Docker and Chrome failed. Joe approved moving seven older
  /private/tmp Texas Joe's ZIPs to Orange Base with hash verification and links.
  Completed 689,358,882 bytes, manifest in Codex Working Cache/tmp/
  preserved-private-tmp-zips-20261202/MANIFEST.json. No contents lost. Docker's
  crashed engine required stop/start; it now compiles normally.
- Native EN before latest header trim: app571592,5656free; RAMtext2840,
  data+bss23624,pool162240. Stack foreground2736 + IRQ436 =3172 conservative.
  `build/native-final-en-{maximum,edit,dry}` PASS. MaxIRQ1782.333us, zero
  misses/late/clips/sheds. R3 edit119.888ms (narrow margin).
- `build/native-final-en-usb-identity` PASS: six identity/safe/ROM cases plus
  180BPM Editor13→14→13 snapshots, CRC, unknown-version refusal, clock/Sideman.
  First failed harness assumed family FM-1; corrected to pinned FM-1_922.
- ES edit PASS R3=115.490ms; ES maximum FAIL R1=13.305ms,5290pixels while audio
  passed1781.042us. Actual worst job: 150x25 last-hit header + one1540px pad.
  New header trim under CPS7 is150x20 (name/icon only), fitting one3360px stripe.
  Must rebuild/retest both languages after this change. ES compile currently
  running. Previous EN native files retained in build/native-review-en.
- Proposal rewritten to reflect actual ternary codec, fixed flam, panel map and
  deferred external-clock/compound-rack work. No install or publication done.

Remaining: final header-fit native qualification both languages; refresh final
WASM/HTML/listening after header change; exact source commit and package with
all receipts, source, inputs, playable pages and handover. Do not mark complete
from the earlier EN receipt; final source needs its own evidence.

See `docs/CPS7-FORMAT.md`. Payload 3,815/3,840 bytes, 25 spare. Base3 packing
reclaims 384 bytes from sixteen C7R1 rhythm grids without restricting density.
Do not substitute sparse storage without a worst-case bound. The performance
pool is 128 entries per **show**, not per song. Existing 727 rack supports
16/32 steps; the arrangement supports 24/48 compound grids separately.

## Original work plan — completed for this review package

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
budget violations. Do not reuse an output directory. Both languages have
passed all three workloads and the virtual USB suite at the final native
code pin above. Retained language directories prevent accidental comparison
against the other language's subsequently rebuilt image.
