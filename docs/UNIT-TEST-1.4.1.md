# Unit test for Compás 1.4.1 RC1

Not yet run. About five minutes, on an FM-1 that holds nothing worth keeping:
installing clears its saved shows.

| Package | SHA-256 |
|---|---|
| `compas-1.4.1-rc1-en.fwsc` | `d48995bf69bf1511efb30da3c66e8e0b5173e31c54987ffc4d4de89cda6b81a4` |
| `compas-1.4.1-rc1-es.fwsc` | `0644de86b214fa185450ad28108d410d6ee7ea7c725ae9d7fc578482a418fe64` |

They build from `cf8cc43` as in BUILDING.md, with version `1.4.1-rc1`.

## Over USB

1. Check the hash and install the English package with the normal updater.
2. The unit reports `FM-1_92210004`. 1.4 reports the same, so keep the install
   log: it is the proof of which build is on the unit.
3. Run `tools/board-unit-check.py`: all 38 grooves start and stop, and the clock
   cases pass.

## At the panel

1. Press **REC** for the 727 page. Turn **PRESETS** all the way right, to
   BEMBÉ 12/8.
2. Press **SAVE** to open THE SHOW. Note the highlighted slot and press **SAVE**
   again. The screen says SET SAVED.
3. Switch the unit off, wait five seconds and switch it on.
4. Press **GLO** and the key of that slot. **Pass:** BEMBÉ 12/8 is there. On 1.4
   it is not.
5. Press **HOME**, turn K1 to change TEMPO and press **SAVE**. **Pass:** SET SAVED, not SAVED FOR
   SESSION.
6. Switch off and on again. **Pass:** the slot still holds BEMBÉ 12/8 with the
   new tempo.

If any step fails, note the slot, the message and the step, and leave the unit
as it is.

## Already checked in the emulator

- Both packages, on both FM-1 flash chips, with CHILENA 6/8 and BEMBÉ 12/8:
  save, power-on and a second save pass. The released 1.4 English package fails
  the same run.
- Both packages boot, play, stop, save and recall, and pass the package guards.
