# Compás 1.4 release candidate

Prepared 2 December 2026; physical USB qualification added 3 December. Not yet publicly released.

- Reversible early/late timing and Tighten for recorded 727 takes, with a deliberate quieter flam before the main hit.
- SEQ cycles pads → steps → timing. Timing: K1 sound, K2 step, K3 offset, K4 Tighten; the physical SEL button toggles flam.
- CPS7 retains up to 128 expressive hit edits across a sixteen-slot show. Older journals load without inventing timing. Capacity refusal is atomic.
- Full browser shows use `.cpshow` v3. Older per-rhythm exports refuse expressive data instead of dropping it.
- Explicit meter, pulse, lane and queued-part information in the browser conductor; optional read-only Editor 14 semantics, with legacy Editor 13 preserved.
- Shared-foundation fixes cover LCD setup, both supported flash chips, USB realtime queues, Editor validation/timeouts, journal preservation, compound accents and smooth Kumbia DRIVE changes.

The factory 38 source-labelled studies and neutral playback remain unchanged. Expressive rack capture is 16/32 steps; existing 6/8 and 12/8 role arrangements retain their separate 24/48-step editor. No external-clock follower or SPP seeking is introduced.

Firmware identity: `FM-1_92210004`. Both downloads contain both languages and differ in first-boot language. Installation clears the journal. Browser show export preserves timing; existing USB Editor 13 does not export or restore native expressive takes. Keep this distinction explicit before any update or downgrade.

The current RC6 packages pass protected-region mutation tests, virtual boot/transport on both flash models, and strict maximum-load audio/display checks. An eight-second packaged Play capture is byte-identical to RC5 in both languages. Both exact RC6 languages also passed on-unit 38-groove Start/Stop, seven clock cases and bounded effects-on runs; English RC6 was restored stopped. RC6 adds a low, steady glow and faster pulse beneath upper-button labels; that visual change is not yet physically qualified. The earlier RC5 image held a 5 kHz matrix scan stopped and playing; RC6 scan timing has not been measured on hardware. The compatible Compás 1.3 rollback/reinstall was exercised on an earlier corrected 1.4 candidate, not RC5 or RC6. Panel expressive SAVE/power-cycle, visual LED legibility and VOLUME-100 PA listening remain pending. The exact official V15 return was not attempted on the unit with m-bootloader; the boot-head protection remains in force. A stopped RC6 Harrison capture confirmed only the muted floor, not analogue output level. See QUALIFICATION-1.4.md for exact scope and hashes.
