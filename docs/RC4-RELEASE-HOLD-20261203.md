# Compás 1.4 RC4 — offline candidate, release held

Source branch: `loudoun-hq/compas-expressive-20261202`, parent `7ebb4b0`.
The physical FM-1 is still running the earlier corrected English 1.4 candidate.
Nothing in RC4 has been installed or published.

## Changes

- TIMER5 now scans the key matrix at 5 kHz. Audio IRQ priority 3; TIMER5
  priority 4. White key labels have a steady dim glow and the upper buttons a
  steady middle glow; active and queued keys retain their separate brightness.
- The screen calls the physical button `SEL`, not `SCL`, in English and Spanish.
- The physical VOLUME knob takes effect on boot. Previously a knob already at
  full was merely remembered, leaving the audio master at zero until it moved.
- Full-screen drawing is split into shorter foreground passes. No LCD work
  moved into the audio interrupt.

## Exact offline packages

| Language | SHA-256 | Bytes | App space free |
| --- | --- | ---: | ---: |
| English | `81689bc87bbb18d3c9375ef6bfdcc45b4b62edf41874b094c2b047235f849ad6` | 610086 | 2892 |
| Spanish | `673366d6e5b8a6cd22e62d066674dfb56b6df64a55cc0132be11442e6c23472e` | 610086 | 2892 |

Local files: `build/compas-1.4-audio-led-candidate/`. Product identity for
both: `FM-1_92210004`. Each package reuses and verifies the matching pinned
Compás 1.3 release envelope; it carries no BB1 application.

## Checks completed

- Real 727-bank host and sanitizer checks passed. `make test` passed with 56
  English and 56 Spanish golden frames and 42 stage screens. The deliberate
  `SEL` wording changes were re-recorded and native/WASM pixels agree.
- Strict 28.5-second English maximum workload: 9667 callbacks, peak audio
  IRQ 1828 µs against a 2901 µs deadline, no deadline miss, late half, clip
  or shed; foreground stack watermark 504 B. R1 8.75 ms, R2 28.20 ms, R3
  97.69 ms complete, all within their separate budgets.
- Both packages boot and report the correct identity and language on both
  P25Q80 and UC25HQ80 virtual flash. Protected-region checks pass and refuse
  altered boot head, loader, BTIF reach and non-erased journal. Two journal
  generations and power-cycle recall pass for each package and virtual chip.
- The new master-at-boot host assertion passes: ADC 900 gives MASTER 88
  without requiring a knob movement.

## Physical output evidence and limits

Joe connected the current physical Compás to a Harrison Flex-10 using a stereo
breakout. He observed about -36 dB on the Harrison meter with input gain at 5,
and about -18 dB with gain fully up, while FM-1 VOLUME was physically full.
The Compás screen showed MASTER 100. Joe confirmed both Harrison channels
were set to LINE with PAD off. He also judged the built-in speaker too quiet.
Those observations keep the audio-level gate open.

A Mac CoreAudio input capture from the Flex-10 showed about -29 dBFS peak on
its first two channels. The second capture was essentially the same because
VOLUME had remained full. After Joe set VOLUME to zero, the same channels fell
to about -83 dBFS peak and -91 dBFS RMS, so the captured signal was Compás.
This paired comparison is strong evidence of low level at this connected
interface, but without input calibration it is not a voltage or dBu rating.
The native digital render is already at full Q15-to-24-bit transfer and some
Kumbia hits reach roughly -6 dBFS. Increasing the final digital gain blindly
could clip those hits and layered arrangements.

## Remaining gates

1. Design and audition a bounded output trim or controlled make-up gain with
   the loudest full-band/Kumbia layers as well as quiet grooves. Give the user
   useful PA level while preventing hard clipping and preserving each kit's
   balance. Re-measure audio IRQ, RAM/stack and the physical Harrison level.
2. Install the revised candidate only after its sound-path change is
   reviewable. Verify that
   a parked full VOLUME knob now sounds immediately after PLAY, and that the
   sixteenth/step lights and upper-button glow read clearly while playing.
   Measure stopped/playing matrix cadence and audio deadlines on the unit.
3. Complete expressive offset/flam/TIGHTEN SAVE and power-cycle recall on
   hardware and physical Spanish package/identity checks.
4. Keep the independent recovery route and compatible Compás 1.3 return
   package pinned. Do not assert an exact official V15 roundtrip on this unit:
   its independent m-bootloader head differs from official V15, and the guard
   correctly refuses a mismatched-head write.

Publication and directory propagation remain held. The monitoring chat has
been told not to treat the earlier physical EN/ES play receipt as a final
release clearance.
