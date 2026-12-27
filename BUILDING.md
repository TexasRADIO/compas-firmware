# Reproduce Compás 1.5

Use the compas-v1.5 tag for both builds. The 1.5 packages are the unchanged RC2 files under their public names. The [packing notes](docs/SPACE-727-PACKING-20261225.md) cover the recording format. The source inputs are included.

- `release-inputs/studio`: declared TR-727 recordings;
- `release-inputs/hanan`: Hanan Cumbia factory sounds and patterns;
- `release-inputs/felucca`: pinned GPL board support and packaging helpers.

Compiler binaries are external. Use the JieLi PI32v2
`jieli-linux-toolchains-20260730.1` toolchain with the Docker image pinned by
`tools/board-target.sh`. Use a separate clean build tree for each language.
No physical FM-1 is used by these commands.

```sh
export COMP_STUDIO="$PWD/release-inputs/studio"
export COMP_BSP="$PWD/release-inputs/felucca"
export COMP_HANAN="$PWD/release-inputs/hanan"
# Set COMP_JIELI to the unpacked pinned JieLi toolchain.
COMP_USB=1 COMP_EMU_STORE=1 COMP_RELEASE=1 COMPAS_CPS7=1 COMPAS_LANG_DEFAULT=0 sh tools/board-target.sh
python3 -B tools/board-emu.py build/board store prepare
```

Use `COMPAS_LANG_DEFAULT=1` for Spanish. The journal-safe application limit is 576,128 bytes. The packager removes the 0x120-byte XIP prefix. The application sizes are 456,228 bytes in English and 456,228 bytes in Spanish, leaving 119,900 and 119,900 bytes respectively.

Public packaging uses the already-published Compás 1.3 English package as the
verified loader/head seed:

- URL: `https://github.com/TexasRADIO/compas-firmware/releases/download/compas-v1.3/compas-1.3-en.fwsc`
- SHA-256: `c86d24df7f3613643e70fc7aa2d9ef3d10632e5bb6132084eb9b40d9d7c6bcb5`

```sh
python3 tools/board-release-package.py \
  "$COMP_BSP" compas-1.3-en.fwsc build/board/emu-store.xip \
  1.5-rc2 en build/compas-1.5-candidate --unit-store
```

Repeat with the Spanish XIP and es language argument. Collect both packages and JSON manifests in the same candidate folder and run `make release-metadata-check`. The expected package hashes are in
`RELEASE.json`. This route preserves the verified loader/head and produces the
same package bytes used for qualification.

The application write envelope is 0x4000–0x92FFF. Update staging is
0xE0000–0xE4FFF. Boot/SPL, BTIF and unit identity/key data lie outside those
ranges. Firmware updates rewrite the CPS7 A/B journal at 0x91000–0x92FFF;
preserve supported fields before updating. Existing USB Editor backups do not
include native expressive timing, Tighten or flams: record those settings
separately. Browser `.cpshow` v3 exports preserve browser-owned shows, not a
complete backup of the connected FM-1.

`make test` runs engine, screen, editor, store and converter checks.

The optional browser build is freestanding WebAssembly. Put a compatible
`clang` and `wasm-ld` on PATH, or set `COMPAS_WASM_CC` and `COMPAS_WASM_LD`
explicitly, set the three release input paths above and run `COMPAS_CPS7=1 python3 tools/board-browser.py`. Run `node tests/live-player.mjs` and `node tests/live-rehearsal.mjs` to check the board and regenerate build/CDMX.cpform alongside build/Compas-1.5-Live.html. Those tools are not needed for the FM-1 package.

### Stationary VOLUME regression

Use the matching package and symbol file from the same build. For each
language, run the following with the pinned fm1-live 0.5.1 emulator. Set
LANG_CODE to en or es. The output path is a local JSON receipt.

```sh
python3 -B tools/board-master-boot.py "$EMULATOR" "$FWSC" "$SECTIONS" \
  --language "$LANG_CODE" --out "build/master-$LANG_CODE.json"
```

The test parks the pot at time zero, before the first ADC read. It saves a
changed Feel setting, reboots with the saved show, checks physical mute,
tests a corrupt copy in temporary virtual flash and compares a later knob
movement. A post-boot pot event alone cannot verify initial volume. The
readings cover digital output and cannot establish analogue PA level.
