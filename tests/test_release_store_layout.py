"""Exercise the actual pinned package encoder, including SDK metadata extents."""
import importlib.util
from pathlib import Path
import struct
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('release', ROOT/'tools/board-release-package.py')
release = importlib.util.module_from_spec(spec)
spec.loader.exec_module(release)


class ReleaseStoreLayout(unittest.TestCase):
    def setUp(self):
        self.pack = release.packager(ROOT/'release-inputs/felucca')
        self.parts = {'uboot.boot': bytes(14536), 'cfg_tool.bin': bytes(range(256))+bytes(127),
                      'cfg/eq_cfg_hw.bin': bytes(range(256))*2+bytes(143)}
        self.pack.sdk_file = self.parts.__getitem__

    def test_old_envelope_reproduces_the_physical_save_blocker(self):
        flash = self.pack.flash_image(b'app', self.pack.KEY)
        self.assertNotEqual(flash[0x91000:0x91004], b'\xff'*4)
        self.assertGreater(0x4120+self.pack.APP_SLOT, 0x92000)

    def test_new_envelope_preserves_app_sdk_and_boot_with_raw_erased_journal(self):
        slot = release.unit_store_slot(self.parts)
        app = bytes((i*17)&255 for i in range(slot))
        original = self.pack.flash_image(b'app', self.pack.KEY)
        flash = release.unit_store_flash(self.pack, app, self.parts)
        self.assertEqual(len(flash), 0x93000)
        self.assertEqual(flash[:0x4000], original[:0x4000])
        self.assertEqual(flash[0x91000:0x93000], b'\xff'*8192)
        decoded = release.sdk_parts(self.pack, flash)
        self.assertEqual(decoded['app'], app)
        for name, data in self.parts.items(): self.assertEqual(decoded[name], data)
        region = bytearray(flash[0x4000:])
        self.pack.sfc(region, 0, len(region), 0, self.pack.KEY)
        app_off, app_size = release.entry_fields(region[32:64])
        cfg_off, cfg_size = release.entry_fields(region[64:96])
        block = cfg_off+cfg_size
        end = block+64+len(self.parts['cfg/eq_cfg_hw.bin'])
        self.assertLessEqual(0x4000+end, 0x91000)
        for entry, data in [(region[:32], region[32:block]),
                            (region[32:64], region[app_off:app_off+app_size]),
                            (region[64:96], region[cfg_off:block]),
                            (region[block:block+32], region[block+32:end])]:
            self.assertEqual(struct.unpack_from('<H', entry, 2)[0], self.pack.crc16(data))
        self.assertEqual(self.pack.APP_SLOT, 0x8dfbc)

    def test_oversize_app_refused_and_encoder_slot_restored(self):
        with self.assertRaises(SystemExit):
            release.unit_store_flash(self.pack, bytes(release.unit_store_slot(self.parts)+1), self.parts)
        self.assertEqual(self.pack.APP_SLOT, 0x8dfbc)


if __name__ == '__main__': unittest.main()
