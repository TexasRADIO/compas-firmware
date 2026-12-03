# Compás 1.4 — offline review handover

Owner: Duke / Codex. Prepared for Joe and the next code/musical reviewer.
This is a private review package, not a public release or an installation.
Public Compás remains 1.3. No hardware was touched in this development pass.

## Start here

Open `START-HERE.html` in the delivery folder. It links the self-contained
English/Spanish players and four listening examples. Click PLAY to enable
audio. If a browser restricts local-file audio, serve the folder locally with
`python3 -m http.server 8786 --bind 127.0.0.1` and open
`http://127.0.0.1:8786/START-HERE.html`. Nothing needs uploading.

The instrument and supplementary timing controls switch together through
Language / Idioma. Older surrounding browser utilities retain their English
labels. The Spanish is a development draft; no personal endorsement by Quetzal
Guerrero is claimed.

## Shared-foundation pass

All F01–F17 items are reconciled in `FOUNDATION-APPLICABILITY.md`, with primary
evidence, code paths and applicability limits. This includes the full LCD setup,
central flash admission, independent USB transport queue, immediate outgoing
MIDI Start, Editor validation/timeout, journal preservation, compound accent
bounds and Kumbia DRIVE continuity. The 727 page redraw now batches short
regions within the unchanged foreground budget; no SPI clock change.

## What is implemented

- The 727 recorder retains a signed offset independently of its nearest step.
  Tighten moves playback toward the grid without destroying that take.
- A selected hit can have a 16 ms, 55%-gain grace stroke. This is a fixed review
  flam, capped to a quarter of a step; it is not an adjustable ratchet.
- Native SEQ cycles pads → steps → timing → pads. Timing mode uses K1 sound,
  K2 step, K3 early/late, K4 Tighten; the physical SEL button toggles flam. First sixteen keys select
  a step, OCT−/+ chooses bar. The existing step page still toggles hits.
- CPS7 preserves 128 edited hits across the sixteen-song show and a Tighten
  amount per slot. Capacity refusal is atomic. Old CPS1–6 data remain readable.
- `.cpshow` v3 carries timing, including when reordering the running order.
  C7R1/text export refuses expressive data rather than silently losing it.
- The browser conductor strip reads meter, pulse unit, selected lane, current/
  queued part and bar from the audio owner. Catalog text supplies genre-specific
  form names; meter is never guessed from the title.
- USB Editor 14 adds an explicitly negotiated read-only semantic snapshot.
  Legacy Editor 13 remains supported. Reconnect drops abandoned transactions;
  both session versions reject intervening edits to supported Editor fields.

See `EXPRESSIVE-CONTROLS.md`, `CPS7-FORMAT.md` and `EDITOR-14-SEMANTICS.md` for
the exact control, storage and protocol contracts.

## Five-minute playing review

1. Open `listening/loose.cpshow` through **Open set or show**, then PLAY.
   The first slot is Cumbia Coast with an authored open-conga timing exercise.
2. In the timing controls select Open conga and step 7. Listen at Tighten 0,
   50 and 100; return to 0. The original offset must return.
3. Enable Flam on that hit. It should add a quieter stroke before the main hit,
   without moving the main hit to a new grid position.
4. Use the on-screen panel to reach 727 and cycle SEQ twice. Compare the native
   timing screen with the supplementary controls. Select a step rather than
   deleting it; the physical SEL button toggles its flam.
5. Stop, SAVE to a song slot, then **Save show**. Reopen that file and check its
   offset, flam and Tighten. Use the full show format, not C7R1/text export.
6. Switch Language / Idioma while playing. Cue a part on the Band page and
   compare the conductor strip with the screen. Try a 6/8 or 12/8 arrangement:
   its dotted-quarter pulse must remain explicit.

The four eight-second WAVs use the same exercise at 0%, 50%, 100% Tighten and
0% with two flams. They are digital WASM renders with master 70 and no added
effects, not physical recordings or new regional source studies.

## Evidence in the package

`MANIFEST.json` and `SHA256SUMS` bind the source, real-bank WASM, native images,
receipts and documents. Native code pin: `0746f9e`; the final source archive may
include subsequent documentation/packaging-only commits. The packaging tool
refuses native source drift in `board/`, `src/`, `web/` or the target build script.
The final native image hashes and source commit are recorded in each language's
`native/*/resources.json`. No FWSC installer package is included.

- Real-bank CPS7 tests interrupt all 15,846 NOR write bytes and verify legacy
  migration, recall, replacement and malformed-record fallback.
- Sample-accurate trigger tests at 60/120/180 BPM cover early/late hits,
  tightening, flams, start/stop, bar wrap and voice/choke order. Further tests
  cover recorded loop wrap, layer off/on, pending cue cancellation and full-show
  SAVE refusal. The timing queue is bounded; it allocates nothing in the IRQ.
- All 38 grooves have identical full DMA output with the feature disabled,
  neutral, and offset plus Tighten 100. This is a digital comparison.
- `make test` passes the baseline suite, 56 EN + 56 ES golden states, native
  frame replay and 42 stage screens. Real-bank feature-off/on comparison also
  checks 56 states per language, masking only the deliberate step-page help
  change at x4..231/y155..163: SEQ now leads to TIMING.
- The preceding expressive review exercised desktop Chrome audio start,
  PLAY/STOP, timing controls and language switching. This foundation pass
  reruns the real WASM browser/control tests and native screen comparisons;
  it does not claim a fresh Chrome or iPhone listening session.
- Native strict runs use a 128-entry take, all fifteen 727 voices, early/late
  flams, 180 BPM, high Feel, four layers and maximum effects/Kumbia settings.
  Both languages have dry, maximum, live-edit and repeated Kumbia DRIVE sweep receipts.
- Nine virtual USB cases per language cover identity, safe/ROM entry,
  Editor 13→14→13 snapshot/CRC negotiation alongside clock/Sideman at 180 BPM,
  UC25HQ80 updater admission, transaction expiry and actual browser wire shapes.
- Eight virtual journal runs per language cover two generations, reboot recall
  and refusal to overwrite an unknown CPS8 bank, on both supported flash chips.
  These do not constitute an actual package write or physical restore cycle.

Compute, transfer and complete columns retain independent maxima and can
overlap. Do not sum them. The README table is generated from the final receipts;
superseded failures are retained separately to explain the redraw corrections.

## Resource comparison

The published 1.3 qualification records an app of 565,852 bytes, 11,396 free,
static RAM outside the effects pool of 25,164 bytes and a conservative linked
stack sum of 3,112 bytes. The earlier 1.4 expressive foundation used 572,608
bytes EN / 572,604 bytes ES; its static RAM was 26,572 bytes outside the
162,240-byte effects pool, and its linked foreground 2,740 + audio/IRQ 436 =
3,176-byte stack sum. These are dated foundation measurements, not RC5 size
pins. Exact RC5 app size is 573,372 bytes EN / 573,368 bytes ES, leaving
2,756 / 2,760 bytes in its 576,128-byte journal-safe slot. The RC5 strict
receipts record a 508-byte foreground stack watermark; do not substitute it
for a linked stack bound.
Across the eight accepted audio/display runs, peak IRQ is 1,870.167 µs,
with no missed/late callbacks, clipping or safety shedding. Worst R3 is
118.630 ms; worst foreground paint pass is 19.942 ms. Both have narrow
margins against their unchanged 120/20 ms limits.
The retained EN/ES resource receipts
are authoritative if a later build changes these figures.

Budget details: data+bss 23,656/73,728 bytes; RAM-resident code 2,840/24,576;
effects pool 162,240/368,640. The conservative combined stack is below the
7,936-byte supervisor reservation; user stack has 24,320 bytes. Runtime supervisor
watermark is an observation of that stack, not a substitute for linked bounds.
The CPS7 journal payload is 3,815/3,840 bytes, leaving 25 bytes independently of
application-code headroom. Do not treat either free-space figure as unlimited.

1.3's historical timing workload and emulator pin differ from this expressive
stress test. Its published peaks of 1,639.5/1,684.7 µs are context, not an isolated
CPU cost measurement for this feature. Use the final review receipts for the
current deadline and peak. Future UI additions must retain the R3 limit; the
live-edit full-page result is close to 120 ms.

## Rebuild

Extract `source/compas-1.4-source.tar.gz`, or clone the supplied Git bundle.
Real Studio 727 data, Hanan input data and the pinned Felucca BSP are included in
`release-inputs/`; their separate provenance and licences remain intact.

Mac tools used:

- WASM linker: `/Volumes/Orange Base/Codex Storage/toolchains/emsdk/upstream/bin/wasm-ld`.
- JieLi: `/Volumes/Orange Base/Codex Working Cache/tmp/jieli-pi32v2-20261115`.
- Docker image pin is in `tools/board-target.sh`; it runs without networking or
  devices. The native build retains compiler/linker hashes.
- Generic fm1-live 0.5.1 SHA256:
  `58e4d6b12d70d4e3f8a3cb692fc86939899ff125570cc4b6f296a4732242f56e`.

Browser: set `COMPAS_CPS7=1`, `COMP_STUDIO=$PWD/release-inputs/studio`,
`COMP_HANAN=$PWD/release-inputs/hanan` and `COMPAS_WASM_LD`, then run
`python3 tools/board-browser.py`. It writes both review HTML entry points.
Run `tools/cps7-check.sh --real`, the three `tests/expressive-*.mjs` scripts,
`tools/timing-audio-parity.sh`, `tools/expressive-pixel-parity.py` and `make test`.

Native: add `COMP_JIELI`, `COMP_BSP=$PWD/release-inputs/felucca`, `COMP_USB=1`,
`COMP_EMU_STORE=1`, `COMP_RELEASE=1`, and `COMPAS_LANG_DEFAULT=0` or 1. Run
`sh tools/board-target.sh`. The fixture build/run command is retained in
`DEVELOPMENT-STATE.md`. Run `tools/board-expressive-emu.py` for dry/maximum/edit,
then `tools/board-expressive-usb.py --foundation` and
`tools/board-foundation-store.py`. Add the `drive` audio case for this foundation
pass, and package with `tools/expressive-package.py --foundation`. Every run needs a fresh output directory.
Retain one language before rebuilding the other; do not compare receipts to
an overwritten image.

## Explicitly not completed or promised

- The 727 take is 16/32 steps. Existing 6/8 and 12/8 arrangements retain their
  24/48-step role editor; expressive compound rack capture needs a new design.
- No external-clock follower, SPP seeking, arbitrary per-lane timing amounts,
  adjustable flam gap/level or new synthesis engine is included.
- No public Editor/web-site deployment, firmware tag, installer update or
  directory submission was performed.
- No new physical key latency, analogue level, SAVE/power-cycle or recovery
  qualification. A later hardware install still needs the exact-device recovery
  gate and a compatible return path. This offline package is not that approval.
- Musical review by regional performers remains valuable. These controls should
  preserve source-labelled grooves, not flatten their differences.

The full development direction is in `COMPAS-1.4-EXPRESSIVE-PROPOSAL.md`.
