# Unit test for Compás 1.4.1 RC2

Not yet run. About eight minutes, on an FM-1 that holds nothing worth keeping:
installing clears its saved shows.

| Package | SHA-256 |
|---|---|
| `compas-1.4.1-rc2-en.fwsc` | `82b6914c46ff452106500e9a44b1094b9c9d3424128ea4a3dbf0e6f8688da405` |
| `compas-1.4.1-rc2-es.fwsc` | `8f641b3ca94828c383a8432a36139c217598b6c87e1e4c1a7dba0bb256a9cd48` |

They build from `9b44aa7` as in BUILDING.md, with version `1.4.1-rc2`.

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

7. Press **GLO**, let go, then press **GLO** again and hold it for a second.
   **Pass:** SAVE UNDONE, and the slot has the tempo from step 2 again.
8. Switch off and on. **Pass:** the slot still has the tempo from step 2.
9. Hold **GLO** the same way. **Pass:** SET SAVED, and the new tempo is back.

Over USB, last: install Big Beat 161 with the normal updater, then install this
package again from Big Beat. **Pass:** both installs finish without the
recovery keys.

If any step fails, note the slot, the message and the step, and leave the unit
as it is.

## Already checked in the emulator

- Both packages, on both FM-1 flash chips, with BEMBÉ 12/8:
  save, power-on and a second save pass. The released 1.4 English package fails
  the same run.
- Undo, power-on, redo, a save after an undo, and undo of the first save, on
  both packages and both flash chips (`tools/board-undo-emu.py`).
- The update code accepts the Big Beat 160 and 161, BB1 2.4, BB-BOB R51 and Telegram 101
  FM-1 packages, and refuses the two SMK-37 packages tried; Big Beat's accepts
  both of these (`tests/board-ota.c`, on the computer).
- Both packages boot, play, stop, save and recall, and pass the package guards.
