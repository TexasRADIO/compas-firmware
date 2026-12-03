#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Refuse packages that could reach protected FM-1 flash regions.

  python3 tools/compas-pkg-assert.py BSP COMPAS.fwsc COMPAS_REFERENCE.fwsc

The reference must be an explicitly pinned published package. New releases use
Compás 1.3; historical BB1 r85 references remain accepted for reproduction.
The loader must match its known hash, package entries must match, flash.bin
must end by 0x93000, and the boot/SPL head must be byte-identical. BTIF and
unit key data are outside the package. The loader's 0x4000-0x93000 application
write envelope is unchanged and includes the show journal; export before update.
"""
import hashlib, importlib.util, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
APP_END = 0x93000
HEAD_END = 0x4000
PROTECTED = (("bootloader head", 0x000000, 0x004000),
             ("BTIF", 0x0E9000, 0x0EA000),
             ("key_mac", 0x0FF000, 0x100000))


def release_tool():
    spec = importlib.util.spec_from_file_location("compas_release", ROOT / "tools/board-release-package.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def check(pack, rel, compas_raw, bb1_raw, unit_store=False):
    """list of (ok, message)"""
    results = []
    bb1_ok = rel.reference_pin(bb1_raw) is not None
    results.append((bb1_ok, "reference is an explicitly pinned published package"))
    if not bb1_ok:
        return results
    ours, theirs = rel.ufw_files(pack, compas_raw), rel.ufw_files(pack, bb1_raw)
    results.append((sorted(ours) == sorted(theirs), f"files match the reference: {', '.join(sorted(ours))}"))
    loader = ours.get("ota.bin", b"")
    results.append((loader == theirs["ota.bin"] and hashlib.sha256(loader).hexdigest() == rel.BB1_LOADER_SHA256,
                    "ota.bin matches the retained, pinned loader byte for byte"))
    flash = ours.get("flash.bin", b"")
    results.append((0 < len(flash) <= APP_END, f"flash.bin is {len(flash):#x} bytes, ending at or before {APP_END:#x}"))
    for name, start, end in PROTECTED:
        if start >= HEAD_END:
            results.append((len(flash) <= start, f"{name} {start:#08x}-{end:#08x}: not in the package"))
    results.append((flash[:HEAD_END] == theirs["flash.bin"][:HEAD_END],
                    f"bootloader head 0x000000-{HEAD_END:#08x}: identical to pinned reference"))
    if unit_store:
        results.append((len(flash) == APP_END and flash[0x91000:APP_END] == b"\xff" * 0x2000,
                        "persistent journal 0x91000-0x93000 is raw erased NOR, outside encrypted app/SDK data"))
    return results


def main(argv):
    unit_store = "--unit-store" in argv
    argv = [arg for arg in argv if arg != "--unit-store"]
    if len(argv) != 3:
        raise SystemExit(__doc__)
    rel = release_tool()
    pack = rel.packager(Path(argv[0]))
    results = check(pack, rel, Path(argv[1]).read_bytes(), Path(argv[2]).read_bytes(), unit_store=unit_store)
    for ok, message in results:
        print(("OK    " if ok else "FAIL  ") + message)
    return 0 if all(ok for ok, _ in results) else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
