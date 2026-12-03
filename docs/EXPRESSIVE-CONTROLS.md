# Compás 1.4 expressive-timing review controls

Development only. These controls require `COMPAS_CPS7=1`; they are not in the
public 1.3 release. No device installation is part of this review.

## Panel

On 727, SEQ cycles **pads → steps → timing → pads**. The steps page still adds
and removes hits. The timing page selects an existing hit without deleting it.

| Control | Timing mode | Spanish screen |
| --- | --- | --- |
| K1 | Sound/lane | SONIDO |
| K2 | Step 1–32 | PASO |
| K3 | Signed offset, −48 to +48 | DESVÍO |
| K4 | Tighten, 0–100 | AJUSTE |
| First sixteen keys | Select a step in the displayed bar | — |
| OCT− / OCT+ | First / second bar | — |
| SEL | Toggle the selected hit's flam | FLAM SÍ / NO |
| SELECT | Change instrument page | — |
| ALGORITHM | Existing Base/Lift/Break Energy control | — |

An offset unit is 1/96 of a sixteenth-note step, not one MIDI clock tick.
Negative is early; positive is late. Tighten 0 retains the stored offset;
100 plays on the grid. Lowering Tighten restores the original placement.
Tighten is one amount for the current rack take, not an independent value per
lane. It does not change the arrangement's authored FEEL or transport PPQN.

Flam adds a grace stroke nominally 16 ms before the main stroke at 55% of its
gain. The gap is bounded by one quarter of a step. PLAY clamps an early first
downbeat to the start; a grace before transport start is omitted. This is an
explicit articulation tool, not a claim that every percussion instrument or
regional style uses the same grace stroke.

The timing editor supports the existing 16/32-step 727 grid. Compound-meter
arrangements retain their existing 24/48-step role editor; this pass does not
silently reinterpret 6/8 or 12/8 as a rack grid.

## Capture and keep

REC on the pad page records the selected lane, including its measured phase.
Capture occurs when the audio owner services the command; this is not a claim
of physical key-scan latency compensation. Step entry remains on the grid.

SAVE stores the take with the song. A show has room for **128 edited hits
across all sixteen songs**, plus a separate Tighten value for each song.
Editing an existing entry is allowed when full; adding another is refused.
Return a hit's offset to zero and turn off its flam to release that entry.
Tighten 100 preserves the original offsets, so it does not free entries.
Copying into another song must also fit the shared pool; refusal leaves the
destination music unchanged. Loading a preset discards the unsaved take.

Portable `.cpshow` version 3 preserves timing and remaps it when the running
order moves. Older shows remain readable. Text and individual C7R1 rhythm
exports refuse an expressive take instead of discarding its timing; use Save
Show. These statements cover tested host/WASM paths and simulated NOR. Physical
save/power-cycle qualification remains outside this offline review.

## Browser and evidence

The real-bank browser offers the same commands in a supplementary timing
fieldset. Both the rendered FM-1 timing page and supplementary timing controls
are bilingual. Language / Idioma changes them together, including while playing.
Older surrounding browser utilities retain their existing English labels.
The conductor strip reports meter, pulse unit, current/queued part, selected
lane and bar from the audio owner. The public website Editor is unchanged.

Tests: `tests/board-timing-panel.c`, `tests/expressive-screen.mjs`,
`tests/expressive-browser.mjs`, plus the capture/playback/journal suites in
`tools/cps7-check.sh`. Native-load evidence and remaining work are recorded in
`DEVELOPMENT-STATE.md`; this guide does not declare the review package complete.
