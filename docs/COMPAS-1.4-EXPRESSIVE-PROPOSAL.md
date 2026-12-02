# Compás 1.4 proposal: feel that belongs to the player

Status: development proposal with a tested foundation; not a release promise  
Baseline: Compás 1.3, `compas-v1.3` (`c89ab66a`)  
Working branch: `loudoun-hq/compas-expressive-20261202`

## Judgment

Compás does not need another unrelated synthesizer. Its strongest claim is that a
working musician can call a culturally specific rhythm, direct a whole
arrangement, and play it without menu-diving. The useful next step is to make
that rhythm breathe under the player's hands while making the machine's state
more legible.

The proposed 1.4 work therefore has four connected themes:

1. preserve the timing a player actually records, then tighten it reversibly;
2. add deliberate percussion articulations, beginning with a true grace-stroke
   flam rather than treating every repeated hit as the same gesture;
3. show meter, pulse, selected lane and the pending musical change together in
   the Editor;
4. define external-clock ownership, song position and clock-loss behavior
   before accepting external MIDI clock.

These are investigations until their musical, storage and real-time gates pass.
Nothing in this proposal authorizes a device install or publication.

## What is already true in 1.3

- Thirty-eight source-labelled groove studies include straight and compound
  meters. Compound studies use dotted-quarter BPM and the engine retains its
  24 PPQN transport contract.
- The 727 sequencer records to the nearest step. It does **not** retain the
  performed distance from that step.
- FEEL adds a small deterministic playback delay in the main arrangement
  engine. It is not a stored performance take and must not be presented as one.
- ROLL exists. A flam does not; a flam is a grace stroke with its own spacing
  and balance, not simply a faster roll.
- Compás sends MIDI clock, Start and Stop. It accepts MIDI Start/Continue and
  Stop. It does not currently claim external-clock or Song Position Pointer
  ownership.
- CPS6 uses two 4 KiB A/B sectors. The present payload is 3,797 bytes inside a
  3,840-byte payload allowance: only 43 bytes remain. Application-image
  headroom does not solve this journal constraint.

## The first development slice

`board/expressive-timing.h` establishes integer-only timing rules without
changing audio output:

- a played offset is stored independently of the grid at 96 units per
  sixteenth step;
- offsets are bounded to plus or minus half a step;
- Tighten 0 preserves the take and Tighten 100 reaches the grid without
  rewriting the source offset;
- event positions wrap correctly around 16-, 24-, 32- and 48-step bars;
- an explicit flam gap is constrained to 4-30 ms and no more than one quarter
  of the current step, so it remains a grace stroke at fast tempi;
- all calculations use whole numbers and allocate no memory.

`tests/board-expressive-timing.c` exercises the transformations at straight and
compound bar lengths, at 44.1 and 48 kHz, and checks that the stored take is not
mutated. The module is not connected to the audio interrupt yet. That is
intentional: a representation should be stable before it acquires a deadline.

## Proposed player experience

### 1. CAPTURE and TIGHTEN

When REC is armed on the 727 page, a hit keeps both its nearest grid step and
its signed played offset. The grid remains familiar Roland-style editing; the
offset belongs to the take.

- `KNOB 3`: TIGHTEN / AJUSTA, 0-100.
- 0 plays the captured offset.
- 100 plays the grid.
- Intermediate values interpolate at playback. Turning the knob never destroys
  the recorded offset.
- A deliberate COMMIT action may bake the current result into a new take, but
  ordinary SAVE must preserve editability.

The name and Spanish copy need Quetzal review before strings are frozen.

### 2. FLAM as an articulation

On a selected 727 step, a flam adds one quieter grace stroke followed by the
main stroke. The first implementation should expose two musically plain
parameters in the Editor:

- GAP: 4-30 ms, capped by tempo as described above;
- GRACE: the grace-stroke level as a percentage of the main hit.

The panel gesture should be tested with players before it is fixed. The leading
candidate is `hold ROLL + tap a lit step`: it is discoverable on the same page
and keeps REC for performance capture. It must not make ROLL's existing live
gesture ambiguous. An accented flam can wait; the first format needs OFF,
NORMAL, ACCENT and FLAM to be unambiguous.

### 3. Editor conductor strip

The Editor should present one stable line containing:

`METER · PULSE · NOW · NEXT · LANE · BAR`

Examples:

- `6/8 · dotted quarter · VERSE A · CHORUS queued · CONGA · 2/8`
- `4/4 · quarter · CHORUS · none · MARACAS · 6/8`

The device remains authoritative. The browser may derive labels from a verified
study ID, but the protocol must expose sufficient semantic state that a later
catalog reorder cannot silently change the meaning.

### 4. External-clock policy before external-clock code

Compás already has a sound internal clock and outbound 24 PPQN. Before it
follows incoming clock, the following must be specified and tested:

- Start resets to the beginning; Continue resumes; Stop does not erase a cue.
- Song Position Pointer either maps exactly to Compás's arrangement position or
  is refused. Approximate seeking is worse than an honest refusal.
- The external source owns tempo and phase while valid clock is present.
- Loss timeout, fallback and reconnect behavior are explicit. Automatic
  internal fallback must not produce an unnoticed phase jump during a show.
- Section cues remain musical at a bar boundary under jitter and clock loss.

No channel number or third-party protocol is inherited by assumption.

## Persistence decision

True captured offsets cannot be added honestly to CPS6's remaining 43 bytes.
Choose one of these paths before a UI says that a take is saved:

1. **CPS7 compact slot codec — preferred.** Keep the portable C7R1 reader, but
   store on-unit rhythm slots as versioned sparse events. Prove a worst-case
   bound, migrate CPS6 atomically and retain A/B recovery.
2. **Editor-owned expressive take.** Export a C7R2 project with offsets and
   articulations, while the unit clearly labels them as unsaved until exported.
   This is useful for development but weaker for a one-man-band instrument.
3. **Global timing only.** Use the four currently reserved C7R1 bytes for a
   non-destructive whole-pattern push/pull and Tighten value. This fits, but it
   does not preserve individual played timing and should not be marketed as
   capture.

The proposal recommends option 1. It is more work, but it respects what SAVE
means on stage.

## Build sequence and gates

### T1 — timing model (started)

- Pure integer model and host tests.
- No audio or format change.
- Gate: native and WASM tests remain bit-identical to 1.3.

### T2 — CPS7 storage study

- Inventory real and adversarial rhythm slots.
- Design a bounded sparse codec with CPS6 import and atomic A/B migration.
- Gate: every possible supported 32-step pattern either fits or is refused
  before erasing; interruption at every byte retains one valid copy.

### T3 — captured offsets

- Keep nearest step plus signed offset in a working take.
- Apply Tighten only at scheduling time.
- Gate: bar wrap, compound meter, simultaneous-hit limit, cue timing and
  export/import round trip.

### T4 — flam scheduling

- Add a fixed-capacity delayed-event queue; no allocation in the IRQ.
- Measure empty, one-flam and maximum-simultaneous-flam cost.
- Gate: no missed audio deadline; full loaded callback remains under the
  established release limit with RAM and linked stack reported.

### T5 — Editor semantics

- Version the snapshot and add meter, pulse, selected lane and explicit pending
  cue fields.
- Reject incompatible editors with a useful message.
- Gate: transaction conflict, disconnect and stale-revision tests; phone and
  desktop layouts show the same musical state.

### T6 — clock-follower experiment

- Implement only after the policy above is approved.
- Gate: Start/Continue/Stop, jitter, SPP decision, cable loss at every phrase
  position, reconnect and queued-section behavior.

### T7 — musician review

- Compare loose capture, 50% Tighten and full grid on conga, güiro and timbal
  parts in cumbia, salsa and compound-meter material.
- A/B flam gap and grace balance on the real 727 bank.
- Reject any default that flattens the source-labelled groove.

## Resource rules

- No drawing, allocation or format conversion in the audio interrupt.
- Report audio callback compute time, RAM, linked stack and package headroom
  against the 1.3 baseline, not merely as standalone numbers.
- Do not consume the updater's temporary area or expand the journal into an
  unqualified flash range.
- English and Spanish strings must pass the existing width/glyph gate.
- Effects-off and expressive-controls-neutral audio must remain bit-identical
  to 1.3.
- A physical install requires the project recovery gate and separate approval.

## Deliberately deferred

- Physical-model percussion is interesting, but it is not a substitute for the
  recorded hand-percussion identity already in Compás. Revisit it only with a
  named musical role and measured tail/voice cost.
- Pixel screen mirroring is not required for 1.4. A semantic Editor view is
  cheaper, clearer and less likely to compete with MIDI clock.
- MIDI-triggered ducking, arbitrary CC assignments and live knob locks need a
  coherent protocol design; they are not borrowed wholesale from another
  instrument.
- A new lead-synth engine would dilute the one-man-band rhythm mission and is
  outside this proposal.

## Decision requested after T2

Once the CPS7 storage study supplies a worst-case size and migration proof,
choose whether 1.4 is:

- **Expressive Performance:** captured timing, Tighten, flams and Editor clarity;
  or
- **Conductor Reliability:** Editor clarity and external-clock policy first,
  with captured timing held for the next release.

Until then, development may continue on reversible primitives and tests, but no
screen should promise that expressive timing has been saved.
