#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Cold-boot an exact Compás package with a stationary physical VOLUME in fm1-live.
Use the release's own symbol table. All NOR operations use temporary files.
"""
import argparse
import array
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import zlib

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('emulator', type=Path)
parser.add_argument('package', type=Path)
parser.add_argument('symbols', type=Path)
parser.add_argument('--language', choices=('en', 'es'), required=True)
parser.add_argument('--out', type=Path, required=True)
args = parser.parse_args()
if not __debug__:
    raise SystemExit('Run with assertions enabled')
sha = lambda data: hashlib.sha256(data).hexdigest()
emu = args.emulator.resolve()
package = args.package.resolve()
assert sha(emu.read_bytes()) == '58e4d6b12d70d4e3f8a3cb692fc86939899ff125570cc4b6f296a4732242f56e'
spec = importlib.util.spec_from_file_location('release', root/'tools/board-release-package.py')
release = importlib.util.module_from_spec(spec)
spec.loader.exec_module(release)
pack = release.packager(root/'release-inputs/felucca')
raw = package.read_bytes()
factory = release.ufw_files(pack, raw)['flash.bin'].ljust(1 << 20, b'\xff')
assert factory[0x91000:0x93000] == b'\xff' * 8192
sections = args.symbols.read_text()
def sym(name):
    offset = int(re.search(r'^([0-9a-f]+).*\s'+name+r'$', sections, re.M)[1], 16) - 0x1c00000
    assert 0 <= offset < 1 << 20
    return offset

def boot(chip, initial, adc, action):
    # A pot event at 900 ms masks the original fault. Set it before the ADC
    # starts, and never send another pot event in a parked-knob case.
    keys = '0:pot:' + str(adc)
    if action == 'moved':
        keys += ',900:pot:1023'
    saving = action == 'save'
    keys += ',1200:e3:+1,1500:9,1590:9^' if saving else ',1200:12,1290:12^'
    with tempfile.TemporaryDirectory() as directory:
        d = Path(directory)
        flash = d/'flash.bin'
        flash.write_bytes(initial)
        env = {k: v for k, v in os.environ.items() if not k.startswith('FM1_')}
        env.update(FM1_STRICT='1', FM1_NO_PLAY='1', FM1_BENCH_KEYS=keys,
                   FM1_DUMPRAM=str(d/'ram'), FM1_BENCH_WAV=str(d/'pcm'))
        subprocess.run([str(emu), '--fwsc', str(package), '--flash', str(flash),
                        '--flash-chip', chip, '--midi', 'none', '--usb', '--bench', '2100'],
                       cwd=d, env=env, stdout=subprocess.PIPE, check=True, timeout=100)
        ram = (d/'ram').read_bytes()
        after = flash.read_bytes()
        pcm = (d/'pcm').read_bytes()
    view = ram[sym('view'):sym('view')+16]
    position = struct.unpack_from('<H', ram, sym('panel')+6)[0]
    level = view[12]
    gain = struct.unpack_from('<I', ram, sym('master_gain'))[0]
    assert position == (1024 if action == 'moved' else adc+1)
    assert ram[sym('panel_lang')] == (args.language == 'es')
    assert view[0] == (not saving) and not view[14]
    assert len(pcm) >= 44100*4
    samples = array.array('h', pcm)
    peaks = [max(map(abs, samples[i::2])) for i in (0,1)]
    assert after[:0x91000] == initial[:0x91000] and after[0x92000:] == initial[0x92000:]
    if saving:
        magic, generation, crc = struct.unpack_from('<4sII', after, 0x91000)
        assert magic == b'CPS7' and generation == 1 and ram[sym('result')] == 12
        assert crc == zlib.crc32(struct.pack('<I', generation)+after[0x91100:0x91100+3815])
    else:
        assert after == initial
    stats = struct.unpack_from('<11I', ram, sym('board_stats'))
    assert not any(stats[i] for i in (2,3,4,10)), stats
    return after, dict(action=action, keys=keys, latched=position, level=level, gain=gain,
                       feel=view[7], peaks=peaks, pcm=sha(pcm), flash=sha(after), callbacks=stats[0])

results = {}
for chip in ('p25q80', 'uc25hq80'):
    saved, write = boot(chip, factory, 0, 'save')
    damaged = bytearray(saved)
    damaged[0x91100] ^= 1  # Simulate a damaged show in this private NOR copy.
    scenarios = [('factory', factory, 1023), ('saved', saved, 512), ('mute', saved, 0),
                 ('fallback', damaged, 1023), ('moved', factory, 0)]
    rows = [boot(chip, flash, adc, name)[1] for name,flash,adc in scenarios]
    original = write['feel'] - 1
    observed = [row['feel'] for row in rows]
    assert observed == [original, write['feel'], write['feel'], original, original], observed
    results[chip] = [write] + rows
    print(chip, [(r['action'], r['level'], r['peaks']) for r in results[chip]], flush=True)

args.out.write_text(json.dumps(dict(scope='Virtual cold boots only', package=sha(raw),
    symbols=sha(args.symbols.read_bytes()), emulator=sha(emu.read_bytes()),
    language=args.language, runs=results), indent=2)+'\n')
for chip, rows in results.items():
    for row, level in zip(rows, [0, 100, 50, 0, 100, 100]):
        assert row['level'] == level and row['gain'] == level*256//100, (chip, row)
        assert all((p > 0) == bool(level) for p in row['peaks']), (chip, row)
