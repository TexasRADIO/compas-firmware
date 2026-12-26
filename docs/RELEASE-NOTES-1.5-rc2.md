# Compás 1.5 RC2

Private test build. It is RC1 with three corrections and nothing else. It has not run on a unit.

- **VOLUME at power-on.** RC1 and 1.4 ignored the knob's position at power-on, so the instrument stayed silent until the knob was moved. It now starts at the knob's level. Found and fixed by Loudoun HQ.
- **Spanish BASS page.** The key ran into the word before it (TONOC). It reads TONO C.
- **Spanish 727 timing page.** The step knob says PASO instead of STEP.

Installing firmware erases the saved show on the unit.

## Checked on the computer and in the emulator

Both language packages, on both flash chips (P25Q80 and UC25HQ80):

- VOLUME at power-on with a new, a saved and a damaged show, and at zero;
- SAVE, power off and recall, including 12/8 and expressive timing;
- undo, redo, and recall after power-off;
- the package guards, and updates to and from Big Beat Build 161 through both products' update code.

Longest audio interrupt at 180 BPM with a full take, English package: 1,984 µs in 6/8, 1,906 µs in 4/4, with the synthesized drums at most equal to those. The project limit is 2,000 µs and the deadline 2,901 µs. No misses. The emulator reads slightly faster than a real unit.
