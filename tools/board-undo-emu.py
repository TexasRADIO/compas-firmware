"""Undo and redo the last SAVE from the panel of an exact .fwsc, both flash chips."""
import argparse, hashlib, importlib.util, json, os, re, struct, subprocess, zlib
from pathlib import Path

root = Path(__file__).resolve().parents[1]
p = argparse.ArgumentParser(description=__doc__)
p.add_argument('emulator', type=Path)
p.add_argument('package', type=Path)
p.add_argument('symbols', type=Path)
p.add_argument('--out', type=Path, required=True)
a = p.parse_args()
sha = lambda data: hashlib.sha256(data).hexdigest()
assert sha(a.emulator.read_bytes()) == '58e4d6b12d70d4e3f8a3cb692fc86939899ff125570cc4b6f296a4732242f56e'
spec = importlib.util.spec_from_file_location('release', root/'tools/board-release-package.py')
release = importlib.util.module_from_spec(spec); spec.loader.exec_module(release)
pack = release.packager(root/'release-inputs/felucca')
raw = a.package.read_bytes()
seed = release.ufw_files(pack, raw)['flash.bin']
seed += b'\xff' * ((1 << 20)-len(seed))
sections = a.symbols.read_text()
def sym(name):
    return int(re.search(r'^([0-9a-f]+).*\s'+name+r'$', sections, re.M)[1], 16)-0x1c00000
def record(data, base):
    magic, generation, crc = struct.unpack_from('<4sII', data, base)
    payload = data[base+256:base+256+3815]
    return (generation, payload) if magic == b'CPS7' and zlib.crc32(struct.pack('<I', generation)+payload) == crc else None
out = a.out.resolve(); out.mkdir(parents=True, exist_ok=False)
def run(chip, name, data, keys=''):
    d = out/chip/name; d.mkdir(parents=True)
    flash = d/'flash.bin'; flash.write_bytes(data)
    env = {k:v for k,v in os.environ.items() if not k.startswith('FM1_')}
    env.update(FM1_STRICT='1', FM1_NO_PLAY='1', FM1_DUMPRAM=str(d/'ram.bin'), FM1_BENCH_KEYS=keys)
    with (d/'run.log').open('w') as log:
        subprocess.run([str(a.emulator.resolve()), '--fwsc', str(a.package.resolve()),
                        '--flash', str(flash), '--flash-chip', chip, '--midi', 'none',
                        '--usb', '--shot', '3500'], cwd=d, env=env, stdout=log,
                       stderr=subprocess.STDOUT, check=True, timeout=120)
    after = flash.read_bytes(); ram = (d/'ram.bin').read_bytes()
    assert after[:0x91000] == data[:0x91000] and after[0x93000:] == data[0x93000:]
    assert not ram[sym('view')+14]
    return after, ram
checks = {}
SAVE = '1500:e3:+1,1800:9,1890:9^'
OPEN = '1500:7,1590:7^,'                 # GLO opens THE SHOW
HOLD = OPEN + '1900:7,3100:7^'           # then GLO alone for 1.2 s
MARK_A, MARK_B = 0x91010, 0x92010


def changed(before, after):
    return [i for i, (x, y) in enumerate(zip(before, after)) if x != y]


def bpm(ram):
    return ram[sym('view') + 7]


for chip in ('p25q80', 'uc25hq80'):
    _, ram = run(chip, 'factory', seed)
    factory = bpm(ram)
    first, _ = run(chip, 'first-save', seed, SAVE)
    second, ram = run(chip, 'second-save', first, SAVE)
    assert bpm(ram) == factory + 2
    # Opening the page and leaving it with a short press asks for nothing.
    same, ram = run(chip, 'short-press', second, OPEN + '1900:7,2500:7^')
    assert same == second and bpm(ram) == factory + 2
    undone, ram = run(chip, 'undo', second, HOLD)
    assert ram[sym('result')] == 13 and bpm(ram) == factory + 1, (chip, ram[sym('result')], bpm(ram))
    assert changed(second, undone) == list(range(MARK_B, MARK_B + 4))
    same, ram = run(chip, 'undo-power-on', undone)
    assert same == undone and bpm(ram) == factory + 1
    redone, ram = run(chip, 'redo', undone, HOLD)
    assert ram[sym('result')] == 12 and bpm(ram) == factory + 2
    assert changed(undone, redone) == list(range(MARK_B + 4, MARK_B + 8))
    _, ram = run(chip, 'redo-power-on', redone)
    assert bpm(ram) == factory + 2
    # A save after an undo replaces the undone copy, from the show now open.
    third, ram = run(chip, 'save-after-undo', undone, SAVE)
    assert ram[sym('result')] == 12 and third[0x91000:0x92000] == undone[0x91000:0x92000]
    _, ram = run(chip, 'save-after-undo-power-on', third)
    assert bpm(ram) == factory + 2
    # The first save goes back to the factory show.
    undone, ram = run(chip, 'undo-first', first, HOLD)
    assert ram[sym('result')] == 13 and bpm(ram) == factory
    assert changed(first, undone) == list(range(MARK_A, MARK_A + 4))
    _, ram = run(chip, 'undo-first-power-on', undone)
    assert bpm(ram) == factory
    # Nothing saved yet: refused, flash untouched.
    same, ram = run(chip, 'nothing-to-undo', seed, HOLD)
    assert same == seed and ram[sym('result')] == 4
    checks[chip] = {'undo': True, 'redo': True, 'powerOn': True, 'firstSave': True, 'marksOnly': True}
receipt = {'scope': 'Exact .fwsc plus its raw flash in strict emulator; no physical device',
           'packageSHA256': sha(raw), 'checks': checks}
(out/'receipt.json').write_text(json.dumps(receipt, indent=2)+'\n')
print(json.dumps(receipt, indent=2))
