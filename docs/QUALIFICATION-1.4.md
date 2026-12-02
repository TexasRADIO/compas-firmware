# Compás 1.4 qualification — release preparation, 2 December 2026

Status: offline and packaged-emulator checks pass; physical release gates pending. No 1.4 device installation or publication has occurred in this pass.

The final EN/ES XIP images differ from the fully qualified foundation images only at byte 89736: the last updater-identity digit changes from 3 to 4. Each file has exactly one changed byte; machine instructions, sound data, displays and storage logic are unchanged. Per-language comparisons and final receipts are in `qualification-1.4/`.

## Final packages

| | English | Spanish |
|---|---|---|
| App bytes | 572,608 | 572,604 |
| Journal-safe space remaining | 4,640 | 4,644 |
| Package bytes | 610,086 | 610,086 |
| Firmware identity | FM-1_92210004 | FM-1_92210004 |

The packages reuse the exact loader/SDK envelope from pinned public Compás 1.3 English. The reference flash and full package are reconstructed byte for byte before packaging. No BB1 binary is required. Loader provenance remains BB1 BAND r85 / Felucca, with its existing GPL notices.

Package guards pass for both languages and reject altered boot heads, loaders, oversized flash and unpinned references. Both actual FWSC packages boot on virtual P25Q80 and UC25HQ80 devices, report the exact identity and default language, and complete PLAY/STOP with no audio misses, late halves or clipping.

Maximum-effects and live-edit strict workloads were rerun for both final identities. Nine virtual USB checks per language pass. The retained foundation runs additionally cover dry audio, rapid DRIVE changes, 15,846 interrupted journal writes, legacy migration, unknown-format protection, both-chip journal recall, all 38 grooves' neutral DMA parity, 56 golden frames per language and 42 stage frames. See REVIEW-1.4-HANDOVER.md and FOUNDATION-APPLICABILITY.md for complete scope.

Final live-edit R3: EN 118.630 ms / ES 115.946 ms. Final maximum/live-edit IRQ peak: 1.801 ms. The unchanged foundation DRIVE workload reaches 1.870 ms; the callback deadline is 2.901 ms, and the review headroom gate is 2.000 ms. R3 and foreground paint retain narrow margins under 120 ms and 20 ms respectively. No limits or SPI clock were raised.

## Remaining before release promotion

- Exact-device independent recovery/return access, final-package install and normal boot.
- Physical USB/clock/transport and native timing controls; CPS7 SAVE, power cycle and recall.
- Installer/browser verification against the final published package hashes and live URLs.
- Directory submissions only after verified publication; no final live tag exists yet.

The shared unit is leased by another hardware task. It has not been interrupted. Analogue output voltage remains unmeasured; digital timing and output checks do not establish it.

## Data portability limit

Firmware updates clear the journal. The bundled browser owner exports expressive `.cpshow` v3 files and rejects lossy legacy exports. Existing USB Editor 13 remains compatible with its current live fields but does not transfer native expressive take data. Its backup must not be advertised as a complete CPS7 show backup. This distinction must appear in the installer and manual.
