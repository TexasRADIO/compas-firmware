# CPS7 development format

2 December 2026. Experimental, enabled only with `COMPAS_CPS7`. The default build still writes CPS4/CPS6; the offline 1.4 review
build enables CPS7 with its playback, portable export and controls. Neither this document nor a passing codec test makes
1.4 a release.

## Allocation and bound

The existing A/B sectors and 256-byte header allowance stay fixed. The payload
budget is 3,840 bytes. CPS6 uses 3,797. Sparse encoding alone cannot guarantee
savings on an arbitrary fully populated user rhythm, so CPS7 uses a fixed base-3
encoding for the grid instead.

Each C7R1 grid has 480 cells: 15 sounds times 32 steps. Each cell is rest, normal
or accented. Five cells have 243 possible states, which fit one byte. Therefore
the grid is exactly 96 bytes instead of 120, at every density. All sixteen slots
save 384 bytes in total. Slot header, original CRC and metadata are preserved
byte for byte. A sixteen-step rhythm retains its zero upper half.

| Payload | Bytes |
| --- | ---: |
| Sixteen song records | 1,376 |
| Sixteen compressed rhythm slots (127 each) | 2,032 |
| Four Kumbia controls and level | 5 |
| Timing extension header and sixteen Tighten values | 18 |
| 128 timing/articulation entries (3 each) | 384 |
| Total | 3,815 |
| Remaining payload allowance | 25 |

The cap is **128 edited hits across the entire saved show**, not per slot.
Unedited hits cost no timing entries. A hit with both an offset and a flam
uses one entry. Existing entries can be changed or removed when full. Adding
the 129th returns a capacity result before modifying anything. A neutral edit
removes its entry and releases capacity. The UI and capture code must surface
this condition before claiming a take was recorded or saved.

## Wire representation

Journal magic is CPS7. Generation, checksum and commit-last header semantics
remain the same. The outer checksum covers the entire 3,815-byte payload and
generation. The two-sector allocation is unchanged.

Each slot is the original bytes 0-15, followed by 96 ternary bytes, followed by
the original bytes 136-150. Ternary cells follow lane order then step order;
the first of each group is the least-significant base-3 digit. Values 243-255
are invalid. Decompression restores the original C7R1 CRC before the board's
existing semantic validator runs.

The 402-byte timing extension contains version 1, count 0-128, sixteen Tighten
amounts 0-100, and 128 three-byte little-endian event words. A word contains:

- bits 0-12: `(slot * 15 + lane) * 32 + step`;
- bits 13-19: signed played offset plus 48, valid 0-96;
- bit 20: flam enabled;
- bits 21-23: zero.

Entries are sorted by key and unique. Unused entries are zero. Neutral entries
(zero offset and no flam) are forbidden. The owner rejects an entry that does
not address an existing hit in its saved rhythm. Offsets remain separate from
Tighten, allowing reversible playback. MIDI remains 24 PPQN; timing units are
an internal fraction of a sixteenth.

## Migration and failure behavior

With the development flag, the real store reader accepts its existing legacy
formats and CPS7. A legacy load initializes an empty timing extension. The
next successful SAVE writes CPS7 to the opposite sector, verifies the payload,
then commits the header. The older sector is not touched during that operation.
An invalid new record falls back to the other valid record, including its
timing and Kumbia settings. If neither validates, factory initialization clears
all partial state.

Conversion uses the existing payload buffer plus one temporary slot. Boot also
retains the timing extension while expanding the compressed slots. This is
foreground/boot work. Linked stack and target flash cost remain qualification
items; this code has no audio callback call site.

## Integrated playback and ownership (development flag)

The active take is independent of saved timing. Recording measures phase at
the command's audio-block boundary; this does not claim sub-scan precision from
the physical keys. SAVE checks destination capacity before changing music.
Recalling a slot restores its timing; preset replacement clears the active take;
deleting a hit deletes its timing. A copy preserves the source slot.

The scheduler uses current and next-step look-ahead. Its fixed 60-event array
covers both main/grace strokes for every current/next lane. Empty takes use the
original path. Tighten 100 with no flam also reproduces the original output.
Grace gap is currently fixed at 16 ms, capped at a quarter step, and grace gain
is 55% of main gain. Main stroke timing stays on its captured/tightened position.
On PLAY, an early first downbeat is clamped to frame zero; a grace stroke before
start is omitted. This is explicit first-bar policy, not a timing-data rewrite.

Real-bank tests exercise exact trigger frames at 60, 120 and 180 BPM and
complete DMA parity over 38 grooves. Target deadline/stack measurements remain
open; passing host tests do not establish the FM-1 cost.

## Scope still to complete

- Expose the active performance take on the panel/browser, finish portable
  copy/move ownership and capacity feedback, and exercise live cue edge cases.
- Give portable exports a versioned timing extension. C7R1 alone cannot carry
  these edits; old import remains supported and silent lossy export is forbidden.
- The present 727 rack format supports 16/32 steps. The arrangement engine's
  24/48-step compound studies must retain their existing behavior; this codec
  does not claim to extend the rack to 48 steps.
- Keep the 1.4 snapshot/protocol version separate from released Editor 13.
- Rebuild target EN/ES, measure callback, RAM and stack, and package for review.

## Reproducible tests

`make build/test-show-codec && build/test-show-codec` checks all 243 ternary
groups, 1,000 complete random/dense/empty shows, exact round trips, malformed
data, full-pool refusal and capacity reclaimed by deletion under ASan/UBSan.

`tests/board-cps7-store.c` uses the actual board and store code with byte-cut
NOR. Compile with `COMPAS_BOARD`, `COMPAS_EMU_STORE`, `COMPAS_UNIT_STORE` and
`COMPAS_CPS7`. Add `COMPAS_HANAN` and the real generated browser bank for CPS6
migration. Each run checks all 7,923 write cut points in both directions:
legacy-to-CPS7 and CPS7-to-CPS7, for 15,846 interrupted saves. No physical flash
is accessed.
## Journal preservation during recovery

Boot checks both headers and outer checksums before selecting the newest usable
record. Unknown nonblank formats, read failures, bad outer checksums and a
semantically rejected boot candidate protect the journal from later automatic
SAVE writes. A blank unpublished header remains reclaimable. A valid fallback
loads as one complete show; it never merges pieces of a rejected candidate.

While protection is active, SAVE reports **SAVED FOR SESSION**. The working show
can still be played and exported, but it will not persist across power-off.
Export before any subsequent repair or update. This integration adds no erase
or repair gesture and does not reinterpret a newer format as an empty show.
