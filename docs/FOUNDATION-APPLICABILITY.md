# Compás 1.4 shared-foundation integration

Receiving review: `1fbdaaa230589eba2684ab75bc8e9b588ac22ba5`.
Input: Joe's Shared-Firmware-Foundation-2026-12-02 ZIP, retained with its
original manifest in `research/foundation-20261202/`. This is a Compás code
audit, not a claim that another instrument's defects necessarily exist here.

## Findings and disposition

| ID | Compás disposition | Code and verification |
| --- | --- | --- |
| F01 | Present; remove duplicated admission policy | `board/flash-chips.h` accepts only P25Q80 and UC25HQ80. Store and provisioning already use it; `usb/runtime.inc` now uses the same macro. No wider chip allowlist. |
| F02 | Fixed | `board/lcd.c` is the exact GPL-3.0-only Felucca 1.8.4 driver overlay, blob `47fcb191ed697ffd5747366c432797d3900befdd`. Full porch/gate/voltage/gamma initialization; original BSP stays pinned. `test_foundation_lcd.py` checks the command sequence and 12 MHz setting. Physical old/new panels remain a later qualification. |
| F03 | Not applicable to this USB profile | `board/usb/src/usb.c` exposes MIDI plus its required AudioControl descriptor, no audio-streaming interface. The macOS audio-interface reordering patch is not transplanted. |
| F04 | Fixed applicable transport-loss case; note queue absent | Incoming MIDI notes are not played. Board STOP has a dedicated flag outside the eight-command mailbox. Outgoing Start/Stop formerly shared the finite SysEx ring; `usb/realtime.h` now preserves final Stop independently, orders Stop→Start and bounds delayed clocks to four. Realtime can legally interrupt SysEx. Unit congestion checks plus native USB coexistence gate. |
| F05 | Fixed actual compound-position shift | `board/hanan.inc` no longer shifts a 32-bit accent mask by positions 32–47. Beyond the rack's grid it contributes no rack accent. UBSan exercises all 48 positions. Valid integer command ranges, sample bounds, 24-bit conversion and maximum-effects finite-output checks remain. No claim of recovery from arbitrary corrupted DSP memory. |
| F06 | Fixed live Kumbia drive transition; existing level ramp retained | Drive now moves one unit per kit sample tick, at most 100 ticks across its range; crossing zero glides too. Neutral factory playback and settled transfer curves stay exact. Kumbia LEVEL already ramps after drive; CLOCK preserves phase and changes sample rate independently of tempo. Drive motion intentionally sounds different during its short settling period. |
| F07 | Present | `panel_master` rejects invalid ADC readings and uses a 12-count deadband; `render_half` ramps intentional master changes across a DMA block. Existing `verify_master` exercises parked noise and endpoints. |
| F08 | Existing intentional articulation | Bass retriggers use the existing 64-sample attack ramp, acid slides preserve their state, and drum chokes reset deliberately. Compás has no Felucca TRIO or Skiff voice lifecycle. Unchanged groove audio and choke/retrigger tests guard this behavior. |
| F09 | Not applicable to absent BLE/follower | No BLE timestamp parser or external-clock-loss follower exists. Local tempo remains the owner after host loss. No borrowed timeout or clock-source takeover is introduced. |
| F10 | Fixed outgoing Start phase; follower/SPP is separate functionality | Start and its first clock now leave when the running audio owner is first observed, instead of one sixteenth later. `board-sideman.c` checks immediate Start and clock counts at six tempos with jitter. Existing incoming Start/Continue are idempotent local PLAY requests; Stop resets local transport. SPP is not supported and Continue is not a song-position resume. This compatibility policy is explicit, not a claim of full MIDI follower support. |
| F11 | Hardened | `editor.inc` checks exact message lengths, 7-bit payloads, scalar target zero, supported domains, handshake state and parameter ranges. Transactions expire after 5 seconds without TX progress, disconnect/re-HELLO discards staged edits, and both Editor 13/14 reject intervening edits to exposed values in the CPS7 build. Tests cover malformed lengths/data, stale revision, timeout and reconnect. |
| F12 | Hardened journal preservation | Boot still falls back to a usable record. Unknown/nonblank headers, read failures, bad outer CRCs and rejected boot candidates protect the journal from SAVE writes. The working show can still be saved for the session and exported. Blank unpublished headers remain reclaimable. No erase/repair UI is silently added. CRC, validation and header-last publication remain; 15,846 cut points exercise interrupted writes. Store and updater are sequential foreground owners; updater admission requires stopped, drained, non-saving board state. |
| F13 | Present; Editor conflict coverage extended | Timing edits are ordered through the audio-owner command queue; active expressive take and saved pool remain separate. Show reorder remaps timing and saved identity, failed browser imports restore prior state. Legacy Editor sessions now also observe local editable-value changes. Tests cover lane changes, cue cancellation, saved lineage, reordering and transaction conflicts. |
| F14 | Present relevant one-core recovery policy | No worker core is used, so no double-render fallback to port. Deadline guard silences output on overrun; failed-boot guard and USB-safe/ROM routes remain. Journal and updater writes stay within existing ranges. This pass performs virtual checks, not a physical restore cycle. |
| F15 | No demonstrated need for optimization | Local byte-copy helpers exist, but no repeated whole-FM-bus copy or measured copy bottleneck was found in this single-core engine. Retain semantics; do not introduce unaligned word access as an unmeasured safety fix. |
| F16 | Not an applicable fix | Compás is single-core and has no failed worker startup/merge path. Adding a worker, voltage policy and fallback would be a separate architecture change requiring its own profiling and hardware qualification. |
| F17 | Already present | `board/fx.c` already runs ROOM at half rate and preserves the dry path. Existing effect-tail and output tests plus native load gates apply. No additional rate reduction. |

## Source evidence and licences

- [Felucca 1.8.2](https://github.com/hugelton/Felucca/releases/tag/v1.8.2): exact newer-chip admission.
- [Felucca 1.8.4](https://github.com/hugelton/Felucca/releases/tag/v1.8.4) and its pinned `firmware/src/lcd.c`: full panel setup. Copyright and GPL notice retained; SHA-256 and blob pin in the provenance JSON.
- [Felucca 1.8.3](https://github.com/hugelton/Felucca/releases/tag/v1.8.3): audio descriptor ordering and TRIO retrigger context; neither is the same Compás code path.
- [Ravel 1.24.1](https://github.com/De-Pattern/Ravel_FM1/releases/tag/v1.24.1): queue release preservation, unreadable-bank preservation and numerical-boundary review prompts. Compás implementations are independently written.
- [X0X 1.3](https://github.com/charlesvestal/fm1-x0x/releases/tag/v1.3): live gain/drive continuity and owner selection prompts; no X0X code copied.
- [Matryoshka 1.32](https://github.com/glvno/matryoshka/releases/tag/v1.32.0): stationary ADC jitter context. Compás already implements deadband and master ramping.

All 17 items have a disposition. New engines, SPP/follower behavior and multicore
architecture are not silently bundled as bug fixes. Original Studio 727 and
Hanan samples, provenance, CPS7 encoding and musical studies are retained.

## Review gates and limits

Run `sh tools/foundation-check.sh` after real-bank generation, then full
`make test`, real-bank board/browser regressions, unchanged-audio/pixel checks,
both official native language builds and strict dry/maximum/live-edit/DRIVE/USB runs.
Both supported flash chips receive virtual save, reboot and protected-format tests.
New pins and measurements belong in the delivery manifest, not copied from the
earlier package. Hardware, analogue output and musician qualification remain
distinct. No device operations or publication are part of this pass.

Protected-journal SAVE reports the existing **SAVED FOR SESSION** result. Export
that working show before a later repair/update. A recognized but semantically
invalid boot candidate is rejected and protected; fallback does not merge partial data.
Older records that are not selected for semantic loading are still checked for
recognized format, readable payload and outer CRC.
