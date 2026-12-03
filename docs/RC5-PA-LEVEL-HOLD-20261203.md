# Compás 1.4 RC5 — louder output, physical release held

Source branch: `loudoun-hq/compas-output-gain-20261203`, based on RC4 `9db5ca6`.
This document records the offline gain build. RC5 was subsequently installed
and tested on the FM-1 in both languages, then returned to English RC5 with
VOLUME zero. See [the physical receipt](RC5-PHYSICAL-20261203.md). It has not
been published.

## Why this build exists

Joe measured the current Compás through a stereo breakout into two Harrison
Flex-10 LINE inputs with PAD off. With the FM-1 displaying MASTER 100 and its
VOLUME fully up, the Harrison indicated about -36 dB at midpoint gain and
about -18 dB at full gain. A Mac capture of those inputs was about -29 dBFS
peak; setting FM-1 VOLUME to zero reduced the same input to about -83 dBFS
peak. See `RC4-RELEASE-HOLD-20261203.md`. These are connected-system readings,
not calibrated output voltage or dBu.

The existing DAC transfer already uses the full Q15-to-24-bit conversion used
by the shared FM-1 audio path. A fixed digital boost would clip hot Kumbia
hits. RC5 instead applies a bounded 4x maximum make-up stage after the effects
and before the DAC. It measures each 128-frame stereo block, immediately
reduces gain where needed to keep the block below -1 dBFS, and releases over
roughly 1.5 seconds. It follows physical VOLUME; VOLUME zero stays silent.
At the neutral settings the original source samples and musical mix remain
unchanged, but the final audio samples are deliberately louder than 1.3/RC4.
Audition remains necessary because a numerical no-clip result cannot establish
that the dynamics sound right.

## Exact offline images

| Language | SHA-256 | Bytes | App bytes | Free app bytes |
| --- | --- | ---: | ---: | ---: |
| English | `3835c38a62d78cbe2d2f3d33816716cb85b345cebc8857c942098b4f5d8b8f9d` | 610086 | 573372 | 2756 |
| Spanish | `21f36c9b9672bd752832e0bb7a77732f49587e1246ba9de6461f4cf3ab0a571a` | 610086 | 573368 | 2760 |

Local packages and manifests: `build/compas-1.4-pa-candidate/`. Both identify
as `FM-1_92210004`. The package builder byte-rebuilt the pinned Compás 1.3
release envelope before reusing its unchanged boot/SDK components; its guard
checked that the protected head matches and that no data is written at or
above `0x93000`. The CPS7 A/B journal region remains erased in the package.
Firmware installation itself clears that journal; previous expressive takes
must be backed up through a compatible route before updating.

## Completed checks

- The host renderer used the real Studio 727 bank and Hanan source data. Across
  38 grooves x three Energy states, groove peak lift was 10.59–12.05 dB and
  RMS lift 11.39–12.05 dB. Kumbia solo peak moved from -6.02 to -1.00 dBFS,
  with RMS lift 5.24 dB; layered Kumbia RMS rose 4.47 dB. All 117 surveyed
  cases had zero sample rails. Receipt: `build/board/pa-gain/receipt.json`.
- `make test`, real-bank `tools/board-host.sh`, `make board-check` with the
  pinned WASM linker, real-bank CPS7 checks, and the three real-WASM expressive
  tests passed. Both 56-frame English and Spanish goldens and 42 stage screens
  passed; the RC4 `SEL` wording is the only deliberate screen change.
- Strict instruction-timed English at 180 BPM with maximum effects: peak IRQ
  1873 us, 508 B foreground stack watermark, zero deadline misses, late halves,
  clips or FX sheds. Spanish: 1922 us and 508 B with the same zero counts.
  Display R1/R2/R3 completed in 8.73/28.10/97.70 ms EN and
  8.86/29.08/98.63 ms ES. The separate 180 BPM expressive edit and rapid-drive
  cases passed, peaking at 1908 and 1917 us respectively. Callback deadline:
  2901 us; review target: 2000 us.
- A 44.8-second mixed English workload (Kumbia, four conductor percussion
  layers, ten 727 manual pads, maximum effects, MIDI clock and USB/Sideman)
  peaked at 1896 us with zero misses, late halves, clips or sheds. It returned
  `FM-1_92210004`, 516 clock packets and an observed 72.07 Hz clock against
  72 Hz expected at 180 quarter BPM. This run used the pinned fm1-live 0.5.1
  binary SHA-256 `58e4d6b12d70d4e3f8a3cb692fc86939899ff125570cc4b6f296a4732242f56e`;
  only the older test script's emulator-hash assertion was locally adapted to
  this known pin for the run. No production source was altered for it.
- The actual EN and ES `.fwsc` packages booted, played, stopped, answered the
  exact identity and reported the correct language on both P25Q80 and UC25HQ80
  virtual chips. Each actual package saved two journal generations and recalled
  the latest after virtual reboot with all other flash regions unchanged.
- The local installer review initially rejected RC5 because it still expected
  the old `0x90000` flash geometry. Its policy now validates the `0x93000`
  release layout, `0x8CA80` app slot and raw erased journal pages. EN and ES
  mock Web MIDI journeys passed including an interrupted-loader resume and
  return-to-stock fixture. Package negative tests refused a changed boot head,
  loader, BTIF reach, occupied journal and unpinned reference. The local review
  copy now follows the revised app-independent recovery rule and says plainly
  that updating clears saved shows; this is not a deployed website change.
- The real-bank browser WASM rebuilt, 17 standalone page modules parsed, and
  the 66-source conductor, timing screen, and v3 show export/import tests passed.
  Real-bank pixel parity found no change across 56 masked states in either
  language, and complete DMA audio for all 38 grooves remained identical when
  expressive timing was disabled, neutral, or tightened to 100.

## Physical gates still open

Exact RC5 EN/ES install, boot, grooves and clock have passed. The matrix scan
was measured on this unit at 4,995.9 ticks/s stopped and 4,995.6 ticks/s
playing at 180 BPM with maximum effects; the lab image was replaced by exact
English RC5. See [the physical receipt](RC5-PHYSICAL-20261203.md).

1. Compare the same Harrison inputs/gain/cable with RC5 VOLUME 100 against
   the prior -29 dBFS capture. Confirm musical loudness and listen for
   pumping, harshness and balance, including Kumbia solo/layer and the busiest
   groove. Meter readings are relative until the interface is calibrated.
2. Visually check step-key stability and upper-button label readability under
   play. Scan cadence alone does not prove either.
3. Finish the on-unit expressive offset/flam/TIGHTEN SAVE and power-cycle
   recall journey. The earlier physical basic tempo recall does not prove it.

The independent m-bootloader and compatible Compás 1.3 return path remain
verified. Do not bypass the official V15 head guard on this unit.

No publication, firmware-hub update or directory propagation follows from the
offline results alone. The monitoring chat remains on hold pending the final
physical result and exact public publication receipt.
