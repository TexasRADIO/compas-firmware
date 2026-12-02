# Compás 1.4: feel that belongs to the player

Offline development review, 2 December 2026. Public baseline: Compás 1.3,
`c89ab66a`, with the later provenance clarification at `71a671a`. Branch:
`loudoun-hq/compas-expressive-20261202`. Exact delivery pins belong in the package
manifest. This document distinguishes implemented choices from proposed work;
it is not release approval.

## Musical purpose

Compás is useful when a performer can choose a sourced rhythm, direct an
arrangement and add their own percussion without losing the groove. Retaining
a player's placement, offering a deliberate grace stroke and making the
conductor easier to read strengthen that job.

The 38 existing studies and their evidence labels remain intact. No default
groove has been humanized with arbitrary randomness. These are tools for the
player, not a claim that one timing treatment is authentic across cumbia,
salsa, son, merengue or their regional families. The fixed flam is an
articulation for review, not a substitute for a percussionist's technique.

## Implemented review scope

### Capture, then tighten without erasing

The 727 recorder keeps the nearest step and a signed played offset. One unit
is 1/96 of a sixteenth step, bounded to −48…+48. Capture measures the phase when
the audio owner services the command; physical key-scan latency compensation
is not claimed.

Tighten 0 preserves that offset, 100 plays the grid, and intermediate values
interpolate at playback. The stored take is unchanged. The amount applies to
the current rack pattern, not independently per lane. It does not rewrite the
arrangement's FEEL or change the quarter-note 24 PPQN contract.

SEQ on 727 cycles pads → steps → timing → pads. Steps adds/removes hits; timing
selects one, with K1 sound, K2 step, K3 early/late, K4 Tighten and SCL flam.
OCT−/+ changes bar. ROLL retains its existing gesture. The timing screen and
supplementary review controls are bilingual. Surrounding legacy browser
utilities retain their existing English labels.

### Grace strokes with a bound

A flam plays a grace 16 ms before the main stroke, at 55% gain. The gap is capped
at one quarter of a step. These are fixed review defaults. The pure utility can
represent other gaps, but the review controls cannot adjust them.

The fixed 60-event queue covers current/next-step scheduling for all fifteen
sounds with one grace each. It allocates no memory in the audio callback.
Choking follows the existing voices. PLAY clamps an early first downbeat to
transport start and omits a grace before start. STOP clears pending events.
Tests cover bar wrap, late hits, layer off/on and cancelled/committed cues.

### SAVE means preserving the take

CPS6 had 43 spare payload bytes. CPS7 uses a density-independent ternary codec
for the existing off/normal/accent grids, reclaiming 384 bytes across sixteen
slots. This supersedes the initial sparse-codec proposal: a dense pattern must
not unexpectedly exhaust its base rhythm storage.

The full payload is 3,815 of 3,840 bytes. It holds 128 edited hits across the
whole sixteen-song show and a Tighten value per slot. Each timing entry takes
three bytes. There are 25 spare payload bytes; application flash is a separate
budget. An edit or copy that cannot fit is refused before altering destination
music. Zero offset plus no flam releases an entry; Tighten 100 preserves it.

The journal remains in its existing A/B sectors. CPS1–6 are readable; CPS7 is
written header-last with CRC. Simulated NOR tests interrupt every one of 15,846
write bytes. No updater staging range is consumed. Old firmware cannot read
CPS7 timing; export before a downgrade.

Portable `.cpshow` v3 preserves/reorders timing with its song. Older shows remain
readable. Individual C7R1 rhythm and text exports refuse expressive data rather
than flattening it. See [CPS7-FORMAT.md](CPS7-FORMAT.md).

### A conductor with explicit meter

The review browser shows meter, BPM pulse unit, pulse position, current/queued
part, selected lane and bar together. Numeric state comes from the audio owner.
Groove labels use the pinned catalog, whose forms differ by musical context.

The native USB adapter preserves Editor 13 for legacy HELLO and negotiates an
Editor 14 semantic TLV explicitly. It rejects unknown extensions, checks
intervening edits at commit and abandons a staged transaction on fresh HELLO.
The public website Editor is unchanged. Exact fields and limits are in
[EDITOR-14-SEMANTICS.md](EDITOR-14-SEMANTICS.md).

## Review gates

The offline package needs source/build hashes, real-bank EN/ES browser players,
native review images and receipts:

- Neutral controls preserve full DMA output for all 38 grooves.
- Native stress includes 128 stored edits, all 727 voices, alternating early/
  late flams, 180 BPM, high Feel, percussion layers and maximum effects.
- Audio peak ≤2 ms within its 2.901 ms deadline; no missed/late callbacks,
  clipping with effects or safety shedding.
- R1 ≤4 ms compute, ≤6,000 px, ≤12 ms complete; R2 touched region ≤40 ms;
  R3 ≤40 ms compute and ≤120 ms complete. Paint passes ≤20 ms. Report compute,
  transfer and complete separately.
- Linked stack/static RAM measured against actual limits; host timing does not
  substitute for the instruction-timed native emulator.
- Legacy EN/ES golden screens, migration, malformed import, copy/reorder and
  atomic refusal tests pass.
- Virtual USB verifies identity, safe/ROM entry and semantic snapshots alongside
  clock/Sideman. This does not establish physical recovery qualification.

Live editing initially exceeded redraw budgets. It now invalidates selected
cells and individual footer columns, and sends full pages in bounded foreground
passes. The delivery's receipts establish the final pin's measured result.

## Compound-meter boundary

Arrangements retain 6/8 and 12/8, dotted-quarter BPM and 24/48-step phrases. The
independent 727 rack remains 16/32 steps. Expressive rack editing is unavailable
on compound arrangements; their existing role editor remains. A straight rack
must not be relabelled as 12/8. A compound rack needs format, phrase-length and
layered-cue tests before exposure.

## Follow-up experiments, not bundled claims

1. **Compound rack:** design 24/48 steps with explicit pulse grouping; recalculate
   worst-case journal capacity rather than extending the 32-step key encoding
   by assumption. Preserve old takes and reject incompatible imports atomically.
2. **Percussionist review:** compare loose capture, 50% Tighten and full grid on
   conga, güiro and timbal; judge grace balance and choking on the actual voices.
   Recording latency and output level need real-device observation.
3. **External clock:** specify Start/Continue, SPP units, meter conversion,
   loss/reconnect and cue ownership before code. Current Compás accepts
   Start/Continue/Stop and sends clock. This review adds neither a clock follower
   nor SPP seeking. A cable-loss policy must never silently jump phase mid-show.
4. **Website Editor:** integrate the semantic TLV in a separate website task with
   identity/schema negotiation and an explicit unsupported-version message.
5. **Deeper articulation:** consider adjustable grace gap/level after musical
   feedback and CPU/storage measurements. A flam is not an arbitrary ratchet.
   Lane push/pull and live locks also need clear saved-versus-transient rules.

Physical-model percussion, a new lead engine, CC ducking and second-core work
remain outside this package. Each needs a concrete musical role and measured
budget rather than copying another instrument's feature list.

## Delivery boundary

No hardware installation or publication is authorized here. This is for code,
screen and listening review. A passing emulator does not establish physical
qualification, analogue voltage or local-musician acceptance. A later install
must satisfy the project's recovery gate for the exact device/package. Studio
727 provenance and Hanan attribution remain separate and unchanged.
