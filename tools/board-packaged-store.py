"""SAVE/reboot the actual package flash, never an artificially erased fixture."""
import argparse, hashlib, importlib.util, json, os, re, struct, subprocess, zlib
from pathlib import Path

root = Path(__file__).resolve().parents[1]
p = argparse.ArgumentParser(description=__doc__)
p.add_argument('emulator', type=Path)
p.add_argument('package', type=Path)
p.add_argument('symbols', type=Path)
p.add_argument('--out', type=Path, required=True)
p.add_argument('--expect-blocked', action='store_true')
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
for chip in ('p25q80', 'uc25hq80'):
    keys = '1500:e3:+1,1800:9,1890:9^'
    first, ram = run(chip, 'first-save', seed, keys)
    if a.expect_blocked:
        assert first == seed and ram[sym('result')] == 11
        checks[chip] = {'oldFailureReproduced': True, 'result': 'SAVED FOR SESSION', 'flashUnchanged': True}
        continue
    one = record(first, 0x91000)
    assert one and one[0] == 1 and ram[sym('result')] == 12, ('first save', chip, ram[sym('result')])
    second, ram = run(chip, 'second-save', first, keys)
    two = record(second, 0x92000)
    assert two and two[0] == 2 and two[1][27] == one[1][27]+1
    _, ram = run(chip, 'reboot', second)
    assert ram[sym('view')+7] == two[1][27]
    checks[chip] = {'generations': [1,2], 'rebootRecall': True, 'outsideJournalUnchanged': True}
receipt = {'scope': 'Exact .fwsc plus its raw flash in strict emulator; no physical device',
           'packageSHA256': sha(raw), 'checks': checks}
(out/'receipt.json').write_text(json.dumps(receipt, indent=2)+'\n')
print(json.dumps(receipt, indent=2))
