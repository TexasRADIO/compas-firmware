# Compás 1.4 RC6 — upper-button light candidate

3 December 2026. This is a physically installed **release candidate**, not a
release. Binary source is `6727818a7a8ce81e1e500c0430c8081a8560b140`.
The change keeps a low LED glow under the upper buttons between their
middle-level pulses and shortens that pulse cycle from five to four matrix
frames. The selected-key and queued-key masks are unchanged. With RC5's
measured 4,995.6 matrix ticks/s and eleven columns, the new pulse cadence is
predicted to be about 113.5 Hz. RC6's actual scan cadence and visual result
have not been measured on the FM-1.

| Package | SHA-256 | App bytes / free space |
| --- | --- | --- |
| English `compas-1.4-rc6-en.fwsc` | `5ca015bd68a27df3de38e98b81e80b470c7efbfecc460a5a99226705d2770dad` | 573,372 / 2,756 |
| Spanish `compas-1.4-rc6-es.fwsc` | `0a4002bab0dcededd1515ce755ee5276e1dd8909f59060beaeb38aeac0240003` | 573,372 / 2,756 |

Both packages are 610,086 bytes, identify as `FM-1_92210004` and pass the
Compás 1.3-referenced boot-head, loader, protected-region and erased-journal
checks. `make test` and `make board-check` pass. Maximum-load strict emulator
checks report 1.873/1.927 ms peak audio IRQ for EN/ES against 2.901 ms,
zero misses or clips, 508-byte stack watermark and R1/R2/R3 under their
budgets. The actual RC6 packages boot on both virtual P25Q80 and UC25HQ80
flash models, report the intended identity and complete Play/Stop.

An eight-second strict packaged Play capture is byte-identical between RC5
and RC6 in each language: stereo PCM SHA-256
`31ba2373986afaa5685e5c8bb8be1c4c06d8def22452c91b56a1ab80199af29b`.
This checks one non-silent journey, not every groove or analogue output. The
full receipts and raw comparisons are retained in
`build/compas-1.4-led-candidate/` in the local review worktree.

RC6's exact-device recovery/return and package-range preflight passed. Its
English and Spanish packages each passed physical USB groove, clock, transport
and bounded effects-on runs; see [the RC6 physical receipt](RC6-PHYSICAL-20261203.md).
The exact RC5 physical scan result remains RC5 evidence only. RC6's visual
key/button qualification, paired Harrison VOLUME-100 capture, listening, and
native OFFSET/FLAM/TIGHTEN SAVE/power-cycle are open.
No tag, GitHub release, website deployment or directory update has occurred.
