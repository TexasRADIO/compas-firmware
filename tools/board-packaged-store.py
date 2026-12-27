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
p.add_argument('--expressive', action='store_true', help='Edit a 727 hit and check its CPS7 timing after reboot')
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
def run(chip, name, data, keys='', duration=3500):
    d = out/chip/name; d.mkdir(parents=True)
    flash = d/'flash.bin'; flash.write_bytes(data)
    env = {k:v for k,v in os.environ.items() if not k.startswith('FM1_')}
    env.update(FM1_STRICT='1', FM1_NO_PLAY='1', FM1_DUMPRAM=str(d/'ram.bin'), FM1_BENCH_KEYS=keys)
    with (d/'run.log').open('w') as log:
        subprocess.run([str(a.emulator.resolve()), '--fwsc', str(a.package.resolve()),
                        '--flash', str(flash), '--flash-chip', chip, '--midi', 'none',
                        '--usb', '--shot', str(duration)], cwd=d, env=env, stdout=log,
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
    if a.expressive:
        # Use the virtual panel throughout. Record a hit on the first rack step,
        # enter Timing, edit offset and Tighten, switch on the flam, then SAVE.
        def tap(ms, key):
            return [f'{ms}:{key}', f'{ms+90}:{key}^']
        events = tap(1300,13) + tap(1600,11) + tap(1900,14) + tap(2200,11)
        for i in range(37):
            if i < 12:
                events.append(f'{2500+100*i}:e4:+1')
            events.append(f'{2540+100*i}:e5:+1')
        events += tap(6500,3) + tap(6900,9)
        third, live = run(chip, 'timing-save', second, ','.join(events), 8000)
        three = record(third, 0x91000)
        assert three and three[0] == 3 and live[sym('result')] == 12
        after, recalled = run(chip, 'timing-reboot', third)
        assert after == third
        for snapshot in (live, recalled):
            take = snapshot[sym('active_take'):sym('active_take')+402]
            assert take[:3] == bytes([1,1,37]), (chip,take[:21].hex())
            word = int.from_bytes(take[18:21],'little')
            assert word == (60 << 13) | (1 << 20), (chip,hex(word))
            assert struct.unpack_from('<I',snapshot,sym('rack_pattern'))[0] & 1
        checks[chip].update(generations=[1,2,3], expressiveRecall=dict(lane=0,step=0,offset=12,tighten=37,flam=True))
receipt = {'scope': 'Exact .fwsc plus its raw flash in strict emulator; no physical device',
           'packageSHA256': sha(raw), 'checks': checks}
(out/'receipt.json').write_text(json.dumps(receipt, indent=2)+'\n')
print(json.dumps(receipt, indent=2))
