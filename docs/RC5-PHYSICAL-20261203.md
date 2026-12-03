# Compás 1.4 RC5 — physical USB result, release still held

3 December 2026. This is a bounded test of the exact RC5 packages on the shared FM-1, not publication clearance. Audio output on the PA, visual LED behavior and native expressive SAVE/power-cycle remain open.

## Exact packages and unit

- English: 610086 B, SHA-256 `3835c38a62d78cbe2d2f3d33816716cb85b345cebc8857c942098b4f5d8b8f9d`.
- Spanish: 610086 B, SHA-256 `21f36c9b9672bd752832e0bb7a77732f49587e1246ba9de6461f4cf3ab0a571a`.
- Both identify as `FM-1_92210004`. Target was the Compás FM-1 at USB `0x01100000`, with one independently checked MIDI pair whose macOS name remained `Big Beat FM1 MIDI`.
- The same unit's independently documented m-bootloader 2.3 / REC-OCT recovery route was retained. The public Compás 1.3 English return package was downloaded and independently verified at SHA-256 `c86d24df7f3613643e70fc7aa2d9ef3d10632e5bb6132084eb9b40d9d7c6bcb5`. This pass did not enter recovery or perform a return write.
- The package guard passed for both RC5 languages against that exact reference: the boot head and loader match, the image ends at `0x93000`, the `0x91000–0x93000` journal is raw erased NOR, and BTIF / key_mac are outside the image. The normal app updater was used; no bootloader or protected-area write was attempted.

## Install and transport

An initial updater entry from running Compás received zero package requests and wrote nothing. A second attempt through the retained native CoreMIDI bridge likewise received zero requests; it was stopped after its bounded observation with USB still enumerating Compás. A read-only editor snapshot showed `playing=1`. Compás's `board_ota_idle()` refuses update entry while playing. MIDI STOP changed `playing` to 0; the next exact-hash English install completed 18 package-check reads, its full write, reboot and identity confirmation. The site staging now tells the player to press STOP if an update does not start.

English RC5: all 38 grooves started and stopped, seven clock cases passed at 60/94/180 straight and 60/180 for both compound studies, with silence after STOP. An effects-on 180 BPM compound-meter soak lasted 120.59 s. Continue/STOP and final `playing=0`, language 0, exact identity passed. Result and raw transport: `build/compas-1.4-pa-candidate/physical-rc5-en/`.

Spanish RC5 installed through the same normal updater and returned with exact identity. All 38 grooves, the same seven clock cases, 10.51 s effects soak, Continue/STOP and final `playing=0`, language 1 passed. Separate protocol-14 checks passed for 4/4, 6/8, 12/8 meter/pulse snapshots and Energy cue/cancel/land. Results: `physical-rc5-es/` and `physical-rc5-es-semantic/` in the same candidate folder.

The exact English RC5 was reinstalled after Spanish testing. A final read-only identity plus brief Start/Stop check returned `FM-1_92210004`, language 0 and `playing=0`. The unit's physical VOLUME remained at zero throughout this USB journey. The final FM-1 app state is English RC5, stopped, USB `0x01100000`.

## Output, LEDs and storage still open

The Harrison Flex-10 remained on two USB input channels. With FM-1 VOLUME zero, the post-install control capture measured peaks of -82.50/-82.33 dBFS and RMS -91.70/-91.45 dBFS. This proves the muted baseline only. Joe's earlier old-build connected-system capture at VOLUME 100 peaked near -29 dBFS. RC5 still needs a paired VOLUME-100 capture with Harrison main output muted, plus listening for level, pumping, harshness and Kumbia balance. The readings are not calibrated volts or dBu.

The RC4 matrix code uses TIMER5 priority 4 at 5 kHz and audio IRQ priority 3. A subsequent bounded Compás lab image exposed the existing scan counters over a read-only Editor PONG. On this exact unit it recorded 25,000 ticks in 5.004 s stopped (4,995.9/s) and 99,945 ticks in 20.007 s at 180 BPM with maximum effects (4,995.6/s); every measured interval was in the 150–300 µs bin. The lab package was then replaced with exact English RC5 and a fresh identity and Start/Stop check passed. The lab-only source and receipt are on branch `loudoun-hq/compas-scan-diagnostic-20261203` at `9c80e916dce61d15c6e9045368ec8432305f3d40`. This qualifies physical scan cadence, not visual key flicker or upper-button label legibility. Do not call the BB-BOB R51 physical fix proof for Compás.

Basic English tempo SAVE/power-cycle passed on the prior corrected candidate. Native RC5 offset/flam/TIGHTEN SAVE and power-cycle recall require panel and power operation. The USB Editor cannot export native CPS7 expressive takes, and firmware installation clears the journal. No complete backup route is claimed. The official V15 boot head does not match this unit's m-bootloader; an exact stock roundtrip was not attempted.

No GitHub release, website deployment, directory submission or physical PA loudness acceptance occurred. Strict emulator audio/RAM/stack and the local RC5 website staging are recorded separately.
