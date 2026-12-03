# Compás 1.4 — physical qualification, 3 December 2026

Both language packages passed the physical USB journey. A rollback to the
published Compás 1.3 package and reinstall of 1.4 also passed. This is a hardware
transport/engine-state receipt, not a listening, panel-button or analogue test.

## Packages and starting state

| Package | SHA-256 | Bytes |
|---|---|---:|
| 1.4 English | `baf9a9ecabe03117835293cbfeebc69cabc4977848ac579342d4e973bffc36ad` | 610086 |
| 1.4 Spanish | `68ab94cde1cab3f8cb0f5f2276c6da6f134412f7f53584e5d1380ec044f819dd` | 610086 |
| Archived 1.3 English return | `c86d24df7f3613643e70fc7aa2d9ef3d10632e5bb6132084eb9b40d9d7c6bcb5` | 610086 |

Fresh preflight identified BB-BOB R47, `FM-1_92361047`, at USB location
`0x01100000`. Earlier reports of Build 950A were not used as the install identity.
The exclusive Compás lease was held throughout the session. The separate Elite
endpoint was excluded. No BB1 package was written or used as a build dependency.

The same unit's retained, matching full-flash reads and successful recovery from
earlier that day identify m-bootloader 2.3 and chip 0x856014. That evidence, rather
than an application-only recovery command, established the retained independent
route. Compás did not operate the physical recovery gesture again. Its pinned
app-only loader writes the app at 0x4000–0x93000; staging is 0xE0000–0xE5000.
The boot head and out-of-app BB-BOB banks were outside those write windows.

## Passed on the unit

- Both final FWSC packages completed normal updater writes and returned the
  exact application identity `FM-1_92210004`.
- English and Spanish default language reports were independently checked.
- All 38 grooves accepted selection and entered playing/stopped state, in each
  language. This does not mean every arrangement was heard to completion.
- Seven MIDI clock cases per language: straight 60/94/180 BPM and both compound
  studies at 60/180 dotted-quarter BPM. Observed clock rates met the existing
  3% mean-rate tolerance. STOP silenced clock output. These are host-arrival
  averages, not a measurement of individual clock jitter.
- Each language completed a 120-second effects-on compound-meter soak at
  180 BPM, with repeated identity and state queries, followed by Continue/Stop.
- Negotiated protocol 14 returned the correct 4/4, 6/8 and 12/8 meter, pulse
  unit and step count. An Energy cue could be armed, cancelled back to the
  current state, and then re-armed and allowed to land. Both languages passed.
- Normal updater rollback 1.4 ES → archived 1.3 EN succeeded. A short 1.3
  Start/Stop check passed, then the exact 1.4 EN package was reinstalled and
  its identity, language, meter/queue data and final stopped state verified.

Machine-readable results and log hashes are in
[`qualification-1.4/physical-20261203/`](qualification-1.4/physical-20261203/).
The journey reuses `tools/board-unit-check.py` with a native CoreMIDI transport;
method and source hashes are in `method.json`. Raw MIDI traces, updater logs
and session transport source remain in the local handover, without publishing
any full-flash device backup.

## Host issues resolved, not firmware failures

The first host guard allowed runtime PID 1209:0001 but omitted the expected
loader PID 1209:0002. The application finished its package check, but the host
refused to open the updater. Read-only enumeration and an `ota-FM-1_900`
handshake confirmed the exact same-port loader; adding that precise identity
allowed the transfer to finish. No app payload write had started before that
correction. macOS also retained the prior Big Beat/FM-1 CoreMIDI label, so tests
used the physical port plus exact application handshake.

A separate pre-install R47 STOP acknowledgement did not arrive and is not
counted as verified. The shell incorrectly continued to the separately
authorized updater command after that check failed. The updater's own identity
and device package check passed. Subsequent operations were individually
invoked with their results inspected; this failed STOP is retained in the
session record rather than reported as a successful preflight action.

## Official-return distinction

Official V15 has a different boot header from this unit's retained m-bootloader
header: 15,080 bytes differ in the first 0x4000 bytes. The official loader writes
that region; Compás requires an exact header match before staging it. No V15
write was attempted, and no guard was bypassed. The Compás 1.3 rollback proves
an app-only return route, not an exact official-V15 roundtrip. A stock-return
qualification needs suitable stock-boot hardware or its separately documented
restore procedure. Both language guides now explain the distinction.

## Handback and remaining limits

At **14:20:05 UTC on 3 December 2026**, the unit was handed back as Compás 1.4
English, stopped, at USB `0x01100000`. All Compás MIDI helpers were closed and
lease PID 41685 exited normally; the lease file was verified absent. Big Beat
and BB-BOB received the explicit handback and must coordinate their next slot.
The physical VOLUME control was not changed by this session.

Physical panel operation, native timing edits followed by SAVE/power-cycle,
analogue output voltage, listening and hardware IRQ counters were not measured.
The instruction-timed emulator results remain the audio/RAM/stack evidence.
No release tag, production deployment or directory propagation occurred in this
hardware pass. Remaining publication gates are recorded in QUALIFICATION-1.4.md.
