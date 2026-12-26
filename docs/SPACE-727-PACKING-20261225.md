# Room for new features: tighter 727 packing, 25 December 2026

Development after 1.4. Not a release and **not run on a unit**. `RELEASE.json`
still describes the published 1.4 packages, which the `compas-v1.4` source
reproduces.

The fifteen 727 recordings were 356 KB of a 573 KB application. They are now
packed with a predictor and Rice codes (`tools/pack727.py` describes the
stream; `fill727()` in `board/board.c` decodes it). The packing is lossless:
the build decodes every clip and compares it before writing the bank.

| | 1.4 | Now |
|---|---|---|
| 727 bank | 355,998 B | 233,440 B |
| Application, EN | 573,372 B | 451,076 B |
| Free below the show journal, EN | 2,756 B | 125,052 B |

Spanish is 4 bytes smaller. The journal, its place in flash and the CPS7
format are unchanged. Static RAM grows by 1,152 bytes, for 32 decoded samples
a voice.

## Checked on the computer

- 1.4 was first rebuilt from source, byte for byte: both applications and the
  English package.
- All 38 grooves give the same digital output as 1.4, sample for sample, over
  2,400 audio blocks each with the real bank.
- `make test`, `make board-check`, the real-bank board model and
  `tools/cps7-check.sh --real` pass.
- `tests/test_board_pack727.py` decodes awkward clips (full-scale steps, noise,
  silence, single samples) under the address and undefined-behaviour sanitizers.
- Both packages boot, play and stop on both virtual flash chips, and a saved
  show survives a restart on both.

Peak audio interrupt in microseconds, `tools/board-expressive-emu.py` cases on
fm1-live 0.5.1 built from source for Linux. The project limit is 2,000 and the
deadline 2,901. No case missed a deadline.

| Case | 1.4 EN | Now EN | Now ES |
|---|---|---|---|
| dry | 1,143 | 1,088 | 1,096 |
| maximum | 1,873 | 1,853 | 1,864 |
| edit | 1,923 | 1,861 | 1,864 |
| drive | 1,842 | 1,893 | 1,910 |

The drive case is 3% higher than 1.4; the other three are lower. Flash is no
longer the limit on new features. The audio interrupt is: about 100 µs remain
under the project's own limit in the heaviest case.

Before a release: a new version and firmware identity, and a run on a unit.
