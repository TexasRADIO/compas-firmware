# Compás 1.4 qualification — updated 3 December 2026

Status: RELEASE HELD pending PA output-level, visual LED/keyboard qualification, expressive panel SAVE/power-cycle and publication. The current RC6 candidate has passed offline real-bank, package-boot and strict audio checks. Its exact English and Spanish packages also passed physical USB groove, clock, transport and bounded effects-on runs on 3 December; English RC6 was restored stopped. The original package/journal overlap is corrected. On an earlier corrected English package, Joe confirmed SET SAVED and tempo 101 recalled after physical power-off/on. A lab-only RC5 scan measured 4,995.9 ticks/s stopped and 4,995.6 ticks/s playing with no long gaps. This does not establish RC6 PA loudness, visual LED behavior or native expressive recall. See [the RC6 physical receipt](RC6-PHYSICAL-20261203.md), [the RC6 offline receipt](RC6-LED-CANDIDATE-20261203.md), [the RC5 physical receipt](RC5-PHYSICAL-20261203.md), [the storage correction](STORE-PACKAGE-FIX-20261203.md) and [the earlier physical receipt](PHYSICAL-1.4-20261203.md).

The earlier corrected EN/ES XIP images differed from the qualified foundation images only at byte 89736: the last updater-identity digit changed from 3 to 4. RC5 is a later build with output gain and matrix-light changes; its audio, display and memory evidence is in [the RC5 handover](RC5-PA-LEVEL-HOLD-20261203.md), with its hardware scope in the RC5 physical receipt. The one-byte statement does not describe RC5. Per-language receipts for the earlier package remain in `qualification-1.4/`.

## Earlier corrected packages, before RC5

| | English | Spanish |
|---|---|---|
| App bytes | 572,608 | 572,604 |
| Space remaining after reserving journal and SDK metadata | 3,520 | 3,524 |
| Package bytes | 610,086 | 610,086 |
| Firmware identity | FM-1_92210004 | FM-1_92210004 |

RC5 has 573,372/573,368 app bytes (EN/ES), leaving 2,756/2,760 bytes of app space. Its exact 610,086-byte package hashes are in [the RC5 physical receipt](RC5-PHYSICAL-20261203.md). The current RC6 pins are in [the RC6 candidate receipt](RC6-LED-CANDIDATE-20261203.md): 573,372 app bytes and 2,756 free in both languages. RC6's on-unit scope is recorded separately in [its physical receipt](RC6-PHYSICAL-20261203.md).

The corrected packages reuse the exact loader and SDK bytes from pinned public Compás 1.3 English, with the SDK configuration relocated below the journal boundary. The reference flash and full package are reconstructed byte for byte before packaging. No BB1 binary is required. Loader provenance remains BB1 BAND r85 / Felucca, with its existing GPL notices. Corrected package pins and emulator receipts are in `qualification-1.4/store-fix-20261203/`.

Package guards pass for both languages and reject altered boot heads, loaders, oversized flash and unpinned references. Both actual FWSC packages boot on virtual P25Q80 and UC25HQ80 devices, report the exact identity and default language, and complete PLAY/STOP with no audio misses, late halves or clipping.

Maximum-effects and live-edit strict workloads were rerun for both final identities. Nine virtual USB checks per language pass. The retained foundation runs additionally cover dry audio, rapid DRIVE changes, 15,846 interrupted journal writes, legacy migration, unknown-format protection, both-chip journal recall, all 38 grooves' neutral DMA parity, 56 golden frames per language and 42 stage frames. See REVIEW-1.4-HANDOVER.md and FOUNDATION-APPLICABILITY.md for complete scope.

Final live-edit R3: EN 118.630 ms / ES 115.946 ms. Final maximum/live-edit IRQ peak: 1.801 ms. The unchanged foundation DRIVE workload reaches 1.870 ms; the callback deadline is 2.901 ms, and the review headroom gate is 2.000 ms. R3 and foreground paint retain narrow margins under 120 ms and 20 ms respectively. No limits or SPI clock were raised.

## Earlier physical session — 3 December 2026, before package correction

The English and Spanish final packages installed through the normal updater and
reported `FM-1_92210004`. Each passed all 38 groove Start/Stop checks, seven
straight/compound clock cases, a 120-second effects-on soak, Continue and stopped
state verification. Both also passed protocol-14 meter/pulse snapshots and
Energy queue/cancel/land checks. Rollback to pinned public Compás 1.3 and reinstall
of the exact English 1.4 package completed; 1.3 also passed a short playback/stop
check. The unit was handed back stopped in English at 14:20:05 UTC, USB location
`0x01100000`; all own MIDI helpers closed and the shared lease released.

This unit carries independently recovered m-bootloader 2.3. The retained same-unit
flash backup's boot header differs from official V15. Compás requires equal boot
headers before staging that official loader, which writes the boot area. No V15
write was attempted and the guard was not weakened. The successful Compás 1.3
roundtrip must not be described as a stock-firmware return.

## Remaining before release promotion

- Physical tempo SAVE/power-cycle passed on an earlier corrected English build.
  RC6 offset, flam and Tighten recall still need their own physical check.
  RC6 EN/ES groove, clock and transport passed; the RC5 scan cadence held under
  load. RC6 PA output and visual LED appearance still need physical assessment.
- Exact official-V15 return remains untested on suitable stock-boot hardware.
  The current unit's independent bootloader must be preserved.
- Installer/browser verification against final published hashes and live URLs,
  bounded deployment and the final release tag remain pending.
- Directory submissions wait for a verified publication receipt.

Joe reports the earlier build was barely audible into a PA at full gain. RC5 added bounded digital make-up gain and retained the full Q15-to-24-bit DAC transfer; RC6 keeps that output path byte-identical in a strict packaged Play capture. A stopped RC6 Harrison capture at physical VOLUME zero measured −82.42/−81.75 dBFS peaks, confirming the input path and muted floor only. Its VOLUME-100 connected-system level and analogue voltage remain unmeasured. Joe also reports selected key lights blink during playback and upper-button legends are hard to read. RC5's TIMER5 matrix scan held a stable 5 kHz under physical load. RC6 adds a continuous dim floor and faster pulse for upper-button legends, but its actual light appearance and readability still need a person at the panel. BB-BOB R51 is related engineering evidence, not proof of Compás behavior.

## Data portability limit

Firmware updates clear the journal. The bundled browser owner exports expressive `.cpshow` v3 files and rejects lossy legacy exports. Existing USB Editor 13 remains compatible with its current live fields but does not transfer native expressive take data. Its backup must not be advertised as a complete CPS7 show backup. This distinction must appear in the installer and manual.
