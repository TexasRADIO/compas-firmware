# Reproduce Compás 1.4

Use the `compas-v1.4` tag to reproduce the published packages. Later source
packs the 727 recordings tighter and builds a smaller application; see
[docs/SPACE-727-PACKING-20261225.md](docs/SPACE-727-PACKING-20261225.md).

This release tree contains the complete corresponding firmware source and
the licensed release inputs used to build Compás 1.4:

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

Use `COMPAS_LANG_DEFAULT=1` for Spanish. In this release, both
languages are 573,372 bytes. The journal-safe application limit is 576,128
bytes, leaving 2,756 bytes each. The exact package and app hashes are pinned
in `RELEASE.json`; run `make release-metadata-check` against the retained RC6
candidate directory to verify the promoted firmware bytes.
The packaged application starts after the 0x120 entry prefix in the XIP image.

Public packaging uses the already-published Compás 1.3 English package as the
verified loader/head seed:

- URL: `https://github.com/TexasRADIO/compas-firmware/releases/download/compas-v1.3/compas-1.3-en.fwsc`
- SHA-256: `c86d24df7f3613643e70fc7aa2d9ef3d10632e5bb6132084eb9b40d9d7c6bcb5`

```sh
python3 tools/board-release-package.py \
  "$COMP_BSP" compas-1.3-en.fwsc build/board/emu-store.xip \
  1.4 en build/packages --unit-store
```

Repeat with the Spanish XIP and filename. The expected package hashes are in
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
explicitly, then run `make`. Those tools are not needed for the FM-1 package.
