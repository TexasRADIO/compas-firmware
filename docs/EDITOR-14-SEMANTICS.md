# Compás expressive review: Editor 14 semantic extension

This is an opt-in extension in the offline 1.4 development build. The public
website Editor is not changed or deployed by this work. The bundled review
player renders the same semantic state directly from its audio owner.

## Negotiation and compatibility

The existing framed SysEx envelope, product ID, CRC and seven-bit packing remain
unchanged. A HELLO payload containing only the protocol version negotiates the
existing Editor build **13**, with its 42-byte raw snapshot. A HELLO payload
`[protocolVersion, 1]` explicitly requests the semantic extension and receives
build **14**. Other extension values or extra payload bytes are rejected.

Build 14 appends TLV scope `0x13`, length 18, to the original snapshot. The raw
snapshot is 63 bytes; its seven-bit packing is 72 bytes. All prior field offsets
are unchanged. This scope is read-only: it does not invent new SET commands.

| Byte | Meaning |
| --- | --- |
| 0 | Semantic schema version, 1 |
| 1 | Flags: bit 0 score, bit 1 playing, bit 2 count-in |
| 2–3 | Meter numerator and denominator |
| 4 | BPM pulse unit: 1 quarter note, 2 dotted quarter note |
| 5–6 | Zero-based pulse position and pulses per phrase; scores use one bar |
| 7–8 | Current and queued part IDs: intro, verse A, verse B, chorus, break, ending; 6 means none |
| 9–10 | Lane kind (0 arrangement role, 1 727 sound, 2 none) and index (255 if none) |
| 11 | Zero-based bar: current arrangement phrase or score bar |
| 12–13 | Zero-based step and steps in the current phrase/bar |
| 14–15 | Current and queued Energy: BASE 0, LIFT 1, BREAK 2; queued 3 means none |
| 16 | Score ID; zero for a groove |
| 17 | Groove study ID, using the pinned source catalog |

The meter and pulse are explicit device values. Text labels may use the matching
catalog, but must not infer meter from a song name or convert dotted-quarter BPM
to quarter-note BPM on the screen. MIDI clock remains quarter-note 24 PPQN.
The arrangement's 24/48-step compound grid is distinct from the 727 rack's
16/32-step grid. The timing controls refuse unsupported compound rack editing.

## Transactions and reconnect

The 1.4 firmware, for both negotiated builds 13 and 14, compares editable BPM,
Feel, groove, Energy/pending Energy, root, clave,
six levels, mutes and five effects at each incoming request. An actual change
advances the opaque revision token. Playhead motion does not. TX_BEGIN remembers
that token; TX_COMMIT refuses a changed token and drops the staged edit. An
explicit stale nonzero base revision is refused at TX_BEGIN. Base zero retains
the existing protocol's unversioned begin behavior, but COMMIT still detects
intervening changes. Revision increments are not a count of gestures.

A valid fresh HELLO drops any abandoned transaction, including when returning
to build 13. Invalid negotiation leaves the existing session intact. This is
reconnect hygiene, not a claim to detect a disconnected cable instantaneously.
The foreground clears the session when USB reports unconfigured. An open
transaction expires after five seconds without TX_BEGIN/accepted SET activity.
Messages must contain only 7-bit data and match supported lengths, domains,
targets and ranges. Native tools may retain empty SNAPSHOT/ABORT/SETTLE forms;
the shared browser's one-byte snapshot scope and two-byte transaction ID on
ABORT/SETTLE are also checked and supported. An ID-bearing abort cannot cancel
a different transaction. Reference: shared `editor-session/index.mjs`, blob
`e25af3d691b4b7463db51984440cd64c4be7fc9c`.
The legacy ACK still means queued, not already audibly applied. The client must
read a later snapshot to confirm the applied value.

This guard covers the existing editable Editor fields. It is not a general
transaction lock over pattern recording, every pad event, show files or an
unimplemented remote timing-write protocol. Expressive edits currently use the
native controls or the bundled WASM owner; the published website adapter stays
on build 13 until a separately reviewed integration.

## Checks

- `tests/board-editor.c`, compiled both with and without `COMPAS_CPS7`: exact
  legacy size/version, semantic negotiation/packing, unsupported scope refusal,
  stale base, intervening local edit, animation-only progress and reconnect.
- `tests/expressive-conductor.mjs`: real WASM for all 38 grooves and 28 scores,
  meter/pulse units, valid playback bounds, queued parts and selected lanes.
- `tests/expressive-browser.mjs`: audio-owner language, semantic messages,
  expressive show round trips and Kumbia snapshot compatibility.

Native virtual-USB results belong in the package's measurement receipt. Host
adapter tests alone do not establish physical transport behavior.
