# Compás 1.4 RC5: remaining on-unit checks

The unit is on English RC5 (`FM-1_92210004`), stopped. The physical VOLUME
was last set to zero. Scan timing has been measured on this exact unit, but
PA loudness, visible key/button lighting and expressive save recall remain
open. Keep the current RC5 installed during these checks.

## 1. PA level and sound

Mute the Harrison's main output first. Keep the same stereo breakout, both
input channels at LINE and PAD off, and gain at the middle setting used for
the earlier −36 dB reading. Set FM-1 physical **VOLUME** to 100. Play a busy
groove and record both Harrison channel peaks; then try Kumbia as a layer and
on its own. Listen with the Harrison main output at a safe level for audibility,
harshness, pumping and Kumbia balance. Return FM-1 VOLUME to zero before
leaving the unit. The Mac can capture the Harrison USB inputs while the main
output is muted; this is a relative dBFS check, not a calibrated voltage.

## 2. Key and button lights

On BAND, start a groove and cue CHORUS from the six central white part keys.
Check that the current and queued part keys remain distinct and readable while
playing. The outer keys are 727 drum pads; inspect them separately. The upper
grey-on-black buttons should have enough steady light to read their legends.
Report any flashing or labels that remain hard to read, with the page and
whether the band was playing or stopped. The measured matrix rate is
4,995.9 scans/s stopped and 4,995.6 scans/s playing; that does not replace
this visual check.

## 3. Native expressive SAVE and power cycle

Load a **4/4 song** with a 727 hit on a known step. Turn SELECT to **727**.
Press **SEQ twice**: the first press opens the sixteen-step grid; the second
opens **727 TIMING**. Confirm the footer says K1 **SOUND**, K2 **STEP**, K3
**OFFSET**, K4 **TIGHT**. If it still says SOUND / TEMPO / HIT / LEVEL, you
are on the pad or step page, so advance SEQ to 727 TIMING before changing
anything.

Use K1 to choose the sound and K2 or a lit step key to choose a step that
already has a hit. Turn K3 until OFFSET reads **+12**. Turn K4 until TIGHT
reads **37**. Press the physical **SEL** button once to show **SEL FLAM ON**;
the button is labeled SEL, not SCL. Press **SAVE** and wait for **SET SAVED**.
**SAVED FOR SESSION** is not a persistence pass.

Power the FM-1 off and on. Return to the same song, sound and step, then
re-enter 727 TIMING with SEQ twice. Confirm OFFSET +12, TIGHT 37 and
SEL FLAM ON. Record the observed values and whether the groove plays. Do not
install another firmware image until this check is recorded: installation
clears the CPS7 journal and the present USB Editor cannot export native
expressive takes.
