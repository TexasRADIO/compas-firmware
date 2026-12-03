# Compás 1.4 RC5 release gates — 3 December 2026

**Status: held.** This ledger separates the exact RC5 evidence from tests of an
earlier corrected candidate and from work still needing Joe at the panel. Do
not tag, publish, deploy or update directories from this receipt alone.

## Exact candidate

| Item | Pin |
| --- | --- |
| Binary source | `e6210d168e3691cbb12be0e1e4c8e6cce05c6bc8` |
| Firmware identity | `FM-1_92210004` |
| English FWSC | 610086 B; SHA-256 `3835c38a62d78cbe2d2f3d33816716cb85b345cebc8857c942098b4f5d8b8f9d` |
| Spanish FWSC | 610086 B; SHA-256 `21f36c9b9672bd752832e0bb7a77732f49587e1246ba9de6461f4cf3ab0a571a` |
| App slot | 576128 B; EN 573372 B / 2756 B free; ES 573368 B / 2760 B free |
| Return | Compás 1.3 EN FWSC SHA-256 `c86d24df7f3613643e70fc7aa2d9ef3d10632e5bb6132084eb9b40d9d7c6bcb5` |

The files and immutable test receipts are in
`build/compas-1.4-pa-candidate/`. `RELEASE.json` is checked against the actual
FWSC bytes, their manifests and slot geometry by `make release-metadata-check`.
The source pin is recorded separately in the build receipts; this metadata
check does not independently rebuild the app from that pin.

## Completed for RC5

| Gate | Result and evidence |
| --- | --- |
| Real-bank native audio, redraw, RAM and stack | EN/ES strict receipts in the candidate folder; maximum callback 1.873/1.922 ms against 2.901 ms deadline, zero misses/clips, 508 B foreground stack; R1/R2/R3 within limits. |
| Build and browser | `make test`, real-bank board checks, 56 English and 56 Spanish golden frames, 42 stage screens, expressive audio parity and RC5 browser WASM passed. |
| Package safety and virtual install | Both FWSC files pass protected-region and journal-erasure checks; virtual P25Q80 and UC25HQ80 boot, identity, two-generation save and return fixtures passed. |
| Physical EN/ES transport | Exact RC5 EN/ES installed. Both played/stopped 38 grooves and seven clock cases. EN effects soak 120.59 s; ES effects soak 10.51 s. ES protocol-14 meter/Energy checks passed. Exact EN RC5 was reinstalled and left stopped with VOLUME zero. See `PHYSICAL-RESULT.md`. |
| Physical key-matrix cadence | Bounded lab diagnostic measured 4995.9 scans/s stopped and 4995.6 scans/s at 180 BPM with maximum effects; all measured scan gaps were 150–300 µs. Exact EN RC5 was restored afterward. This is timing evidence, not visual acceptance. |
| Installer/website staging | Local EN/ES mock installer journeys and 43 website tests passed; staged assets and metadata match RC5. The site branch at `95185e0e` also repairs clean install/play/Sideman URLs that returned 404 in the local production server; the built routes, rendered guide, exact asset readback and mock MIDI journey now pass locally. No deployment occurred. See `SITE-STAGING.md` and `SITE-LOCAL-ROUTES.md`. |

## Still required before release

| Gate | Required observation |
| --- | --- |
| PA level and sound | With the same Harrison Flex-10 LINE inputs, PAD off, gain and stereo breakout, capture RC5 at physical VOLUME 100 and compare with the prior old-build ~-29 dBFS connected-system peak. Listen at safe main-output level to a full groove and Kumbia solo/layer for adequate volume, balance, pumping and harshness. Current RC5 capture is VOLUME-zero floor only. Connected-system readings are not calibrated volts or dBu. |
| Key and upper-button visibility | Observe selected step-key stability and readability of unselected upper-button legends while playing. The scan counter alone cannot establish this. Current code gives upper buttons a middle-level pulse on one of every five 454 Hz matrix frames, about 91 Hz, without a dim pulse between. Selected step lights use the separate full-brightness mask. If the upper row visibly flickers or remains too dim, qualify a lighting change before release; do not call scan cadence visual proof. |
| Native expressive persistence | On exact RC5, set OFFSET +12 and TIGHT 37 on the 727 TIMING page, enable FLAM with physical SEL, SAVE and power-cycle; verify these values return. A basic TEMPO 101 SAVE/power-cycle passed only on the earlier corrected candidate. The display text `SAVED FOR SESSION` is not a persistent-save pass. See `PANEL-REHEARSAL.md`. |
| Release publication | After physical acceptance, promote only the verified package/source pins; then verify the public GitHub tag/assets, installer, player, guide and directory metadata from their actual URLs. A local site build is not a live route. The [dated public baseline](PUBLIC-BASELINE-1.4-20261203.md) found that the current installer still advertises 1.1 while both linked firmware files and the guide return HTTP 404. |

The unit's independently documented m-bootloader 2.3 / REC-OCT route and pinned
Compás 1.3 app return remain available. Exact official V15 return was not
attempted because this unit's independent bootloader head differs from the
official V15 head. Do not bypass that guard. Firmware installation clears CPS7
shows; the current USB Editor cannot export native expressive takes, so do
not imply that its export protects those takes.
