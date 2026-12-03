#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Package Compás using the verified boot/SDK envelope from a retained Compás release.

  python3 tools/board-release-package.py BSP Compas-1.3-en.fwsc APP.xip VERSION LANG OUT_DIR --unit-store

The reference must match an explicit published pin. Its flash and package must
rebuild byte-identically before its unchanged loader/SDK parts are reused.
The original BB1 r85 reference remains accepted for historical reproduction;
new releases use Compás 1.3 and need no BB1 binary or emulator.
The loader writes 0x4000-0x93000; installation clears the show journal.
"""
import hashlib, importlib.util, json, re, struct, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BB1_R85_SHA256 = "7c3c9524d2b689fb095017a2ee2fb1c1a475a9be3182f5055faf62274d74e367"
BB1_PRODUCT = "FM-1_92200201"
BB1_LOADER_SHA256 = "a48ee499520cb16750e2504264bd8a8cd3e13ea953bbf319537cb840eb0d2115"
XIP_PREFIX = 0x120
JOURNAL_START = 0x91000
JOURNAL_END = 0x93000
REFERENCE_PACKAGES = {
    "c86d24df7f3613643e70fc7aa2d9ef3d10632e5bb6132084eb9b40d9d7c6bcb5": ("Compás 1.3 English", "FM-1_92210003"),
    "338f313653664c7f2ae9b8bd2e791c4c3cda7d9566eff1146aebcda3f9486e1e": ("Compás 1.3 Spanish", "FM-1_92210003"),
    BB1_R85_SHA256: ("BB1 BAND r85 (historical reproduction)", BB1_PRODUCT),
}

def reference_pin(raw):
    return REFERENCE_PACKAGES.get(hashlib.sha256(raw).hexdigest())



def packager(bsp):
    path = bsp / "tools/fm1pkg_make.py"
    pins = json.loads((ROOT / "board/BSP.json").read_text())["files"]
    if hashlib.sha256(path.read_bytes()).hexdigest() != pins["tools/fm1pkg_make.py"]:
        raise SystemExit("The packager differs from the pinned BSP.")
    spec = importlib.util.spec_from_file_location("fm1pkg_release", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def logical(raw):
    """the .fwsc without its 20 identity marker bytes"""
    out = bytearray()
    for i in range(20):
        out += raw[i * 0x30:i * 0x30 + 0x2F]
    return bytes(out + raw[20 * 0x30:])


def ufw_files(pack, raw):
    """{name: bytes} from a .fwsc, read the way fm1pkg.js reads it"""
    img = logical(raw)
    head = bytearray(img[:0x40])
    pack.enc(head, 0, 0x40)
    count = struct.unpack_from("<H", head, 8)[0]
    files = {}
    for i in range(count):
        e = bytearray(img[0x40 + i * 0x50:0x90 + i * 0x50])
        pack.enc(e, 0, 0x50)
        offset, size = struct.unpack_from("<II", e, 8)
        name = bytes(e[0x40:0x50]).split(b"\0")[0].decode()
        files[name] = img[offset:offset + size]
    return files


def entry_fields(blob):
    """(offset, size) of a 32-byte JLFS entry"""
    return struct.unpack_from("<II", blob, 4)


def sdk_parts(pack, flash):
    """uboot.boot, cfg_tool.bin and cfg/eq_cfg_hw.bin as BB1's flash carries them"""
    head = bytearray(flash[:0xA0])
    for o in range(0, len(head), 32):
        pack.enc(head, o, 32)
    spl_off, spl_len = entry_fields(head[32:64])
    region = bytearray(flash[0x4000:])
    pack.sfc(region, 0, len(region), 0, pack.KEY)
    cfg_off, cfg_len = entry_fields(region[32 + 32:32 + 64])        # second app-area entry: cfg_tool.bin
    app_off, app_len = entry_fields(region[32:64])
    block = cfg_off + cfg_len
    eq_off = block + 32                                             # cfg directory, then its eq entry
    _, eq_len = entry_fields(region[eq_off:eq_off + 32])
    return {"uboot.boot": bytes(flash[spl_off:spl_off + spl_len]),
            "cfg_tool.bin": bytes(region[cfg_off:cfg_off + cfg_len]),
            "cfg/eq_cfg_hw.bin": bytes(region[eq_off + 32:eq_off + 32 + eq_len]),
            "app": bytes(region[app_off:app_off + app_len])}


def unit_store_slot(parts):
    """Keep the app AND SDK directory out of both raw journal sectors."""
    metadata = len(parts["cfg_tool.bin"]) + 64 + len(parts["cfg/eq_cfg_hw.bin"])
    # Keep the following SDK file aligned, leaving any final gap erased.
    return (JOURNAL_START - 0x4000 - XIP_PREFIX - metadata) & ~31


def unit_store_flash(pack, app, parts):
    """Use the pinned encoder with a bounded slot; never patch encrypted CRCs."""
    original_slot = pack.APP_SLOT
    try:
        pack.APP_SLOT = unit_store_slot(parts)
        flash = pack.flash_image(app, pack.KEY)
    finally:
        pack.APP_SLOT = original_slot
    if flash[JOURNAL_START:JOURNAL_END] != b"\xff" * (JOURNAL_END-JOURNAL_START):
        raise SystemExit("The packaged journal is not raw erased NOR.")
    return flash


def main(argv):
    unit_store=bool(argv and argv[-1]=='--unit-store')
    if unit_store: argv=argv[:-1]
    if len(argv) != 6:
        raise SystemExit(__doc__)
    bsp, bb1_path, xip_path, version, lang, out = Path(argv[0]), Path(argv[1]), Path(argv[2]), argv[3], argv[4], Path(argv[5])
    if not re.fullmatch(r"[0-9A-Za-z.-]+", version) or lang not in ("en", "es"):
        raise SystemExit("version is letters, digits, dots; language is en or es")
    pack = packager(bsp)
    bb1 = bb1_path.read_bytes()
    reference = reference_pin(bb1)
    if reference is None:
        raise SystemExit("Not a pinned release reference.")
    reference_name, reference_product = reference
    files = ufw_files(pack, bb1)
    flash, loader = files["flash.bin"], files["ota.bin"]
    if hashlib.sha256(loader).hexdigest() != BB1_LOADER_SHA256:
        raise SystemExit("The retained release loader differs from the pin.")
    parts = sdk_parts(pack, flash)
    pack.sdk_file = lambda name: parts[name]
    # Proof: BB1's flash and package rebuild exactly from the extracted parts.
    if pack.flash_image(parts["app"], pack.KEY) != flash:
        raise SystemExit("The reference flash image does not rebuild from its parts.")
    if pack.ufw(flash, loader, reference_product) != bb1:
        raise SystemExit("The reference package does not rebuild from its parts.")
    xip = xip_path.read_bytes()
    if xip[:XIP_PREFIX] != b"\xFF" * XIP_PREFIX:
        raise SystemExit("Expected the linked XIP image (0x120 bytes of 0xFF, then the app).")
    app = xip[XIP_PREFIX:]
    app_limit=unit_store_slot(parts) if unit_store else pack.APP_SLOT
    identity = re.search(r'#define FELUCCA_ID "([^"]+)"', (ROOT / "board/usb/identity.h").read_text())[1]
    if identity.encode() + b"\0" not in app:
        raise SystemExit("The app does not carry the Compás updater identity; build with COMP_USB=1.")
    if len(app) > app_limit:
        raise SystemExit(f"app {len(app)} B exceeds its declared limit {app_limit} B")
    compas_flash = unit_store_flash(pack,app,parts) if unit_store else pack.flash_image(app, pack.KEY)
    raw = pack.ufw(compas_flash, loader, identity)
    check = sdk_parts(pack, compas_flash)
    if check["app"][:len(app)] != app or any(check[k] != parts[k] for k in ("uboot.boot", "cfg_tool.bin", "cfg/eq_cfg_hw.bin")):
        raise SystemExit("The Compás package does not decode back to its parts.")
    # Protected regions (tools/compas-pkg-assert.py): refuse before writing anything.
    spec = importlib.util.spec_from_file_location("compas_pkg_assert", ROOT / "tools/compas-pkg-assert.py")
    guard = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(guard)
    failed = [m for ok, m in guard.check(pack, guard.release_tool(), raw, bb1, unit_store=unit_store) if not ok]
    if failed:
        raise SystemExit("Protected-region check failed: " + "; ".join(failed))
    out.mkdir(parents=True, exist_ok=True)
    name = f"compas-{version}-{lang}.fwsc"
    (out / name).write_bytes(raw)
    manifest = {"file": name, "bytes": len(raw), "sha256": hashlib.sha256(raw).hexdigest(), "product": identity,
                "language": lang, "app": {"bytes": len(app), "slot": app_limit, "free": app_limit - len(app),
                "sha256": hashlib.sha256(app).hexdigest()},
                "loader": {"from": reference_name, "sha256": BB1_LOADER_SHA256},
                "reference": {"name": reference_name, "sha256": hashlib.sha256(bb1).hexdigest()},
                "referenceRoundTrip": "flash image and package rebuilt byte-identical",
                "protectedRegions": "head identical to pinned reference; nothing at or above 0x93000 (BTIF, key_mac)",
                "layout": ("Compás envelope; app and SDK metadata end before 0x91000; raw erased A/B show at 0x91000-0x92FFF" if unit_store else
                           "standard Compás (app 0x4000-0x93000); no saved show on the device"),
                "savedShowSurvivesPowerOff": unit_store,
                "savedShowSurvivesFirmwareUpdate": False}
    (out / f"compas-{version}-{lang}.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(json.dumps(manifest, indent=2))


if __name__ == "__main__":
    main(sys.argv[1:])
