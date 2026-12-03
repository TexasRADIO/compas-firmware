#!/usr/bin/env python3
"""Compare the actual output stage with the unmastered reference on the real banks.

COMP_STUDIO=/path/to/studio COMP_HANAN=/path/to/hanan python3 tools/board-pa-gain.py
Host measurement only: it does not estimate analogue voltage or touch an FM-1.
"""
import csv
import hashlib
import io
import json
import os
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
os.chdir(root)
studio = Path(os.environ['COMP_STUDIO']).resolve()
hanan = Path(os.environ['COMP_HANAN']).resolve()
out = root / 'build/board/pa-gain'
out.mkdir(parents=True, exist_ok=True)

for script, args in [('score.py', []), ('board-bank.py', [str(studio)]),
                     ('board-piano.py', ['--compact']), ('board-set.py', ['board/set.json']),
                     ('board-hanan.py', [str(hanan)])]:
    subprocess.run([sys.executable, 'tools/' + script, *args], check=True, stdout=subprocess.DEVNULL)

pcm = (root / 'build/board/727.pcm').resolve()
packed = (root / 'build/board/727.pack').resolve()
asm = out / 'bank.S'
if sys.platform == 'darwin':
    header = '.section __TEXT,__const\n.balign 2\n.globl _compas_pcm727\n_compas_pcm727:\n'
    middle = '.globl _compas_packed727\n_compas_packed727:\n'
else:
    header = '.section .rodata,"a",@progbits\n.balign 2\n.globl compas_pcm727\ncompas_pcm727:\n'
    middle = '.globl compas_packed727\ncompas_packed727:\n'
asm.write_text(header + f'.incbin "{pcm}"\n' + middle + f'.incbin "{packed}"\n')
cc = os.environ.get('CC', 'cc')
subprocess.run([cc, '-c', str(asm), '-o', str(out / 'bank.o')], check=True)

def run(label, bypass):
    exe = out / label
    command = [cc, '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
               '-DCOMPAS_BOARD', '-DCOMPAS_HANAN', '-DCOMPAS_CPS7']
    if bypass:
        command.append('-DCOMPAS_OUTPUT_GAIN_BYPASS')
    command += ['-Iboard', '-Isrc', '-Ibuild', '-Ibuild/board',
                'tests/board-pa-level.c', 'src/engine.c', 'board/board.c',
                'board/piano.c', str(out / 'bank.o'), '-lm', '-o', str(exe)]
    subprocess.run(command, check=True)
    data = subprocess.check_output([str(exe)], text=True)
    (out / (label + '.csv')).write_text(data)
    rows = {(r['groove'], r['energy']): r for r in csv.DictReader(io.StringIO(data))}
    assert len(rows) == 38 * 3 + 3
    return rows

raw, mastered = run('raw', True), run('mastered', False)
assert raw.keys() == mastered.keys()
gain = lambda k, field: float(mastered[k][field]) - float(raw[k][field])
studies = [k for k in raw if k[0].isdigit()]
assert len(studies) == 114
assert all(int(r['rails']) == 0 for r in raw.values())
assert all(int(r['rails']) == 0 for r in mastered.values())
assert all(int(r['peak']) <= 29204 for r in mastered.values())
assert -12.0 < max(float(raw[k]['peak_dbfs']) for k in studies) < -11.0
assert -6.1 < float(raw['kumbia-solo', '0']['peak_dbfs']) < -5.9
assert min(gain(k, 'peak_dbfs') for k in studies) >= 10.5
assert min(gain(k, 'rms_dbfs') for k in studies) >= 11.3
assert 4.0 < gain(('kumbia-solo', '0'), 'peak_dbfs') < 6.0
assert gain(('kumbia-layer', '0'), 'rms_dbfs') >= 4.0
assert gain(('layer-fx-pads', '0'), 'rms_dbfs') >= 11.0

receipt = {
    'scope': 'Host board renderer with real 727 and Hanan banks, no physical unit or analogue voltage',
    'cases': len(raw), 'grooveEnergyCases': len(studies),
    'bankSHA256': hashlib.sha256(pcm.read_bytes()).hexdigest(),
    'hananSHA256': hashlib.sha256((root / 'build/board/hanan-data.inc').read_bytes()).hexdigest(),
    'groovePeakLiftDb': [round(min(gain(k, 'peak_dbfs') for k in studies), 2),
                         round(max(gain(k, 'peak_dbfs') for k in studies), 2)],
    'grooveRmsLiftDb': [round(min(gain(k, 'rms_dbfs') for k in studies), 2),
                        round(max(gain(k, 'rms_dbfs') for k in studies), 2)],
    'special': {k[0]: {'rawPeakDbfs': float(raw[k]['peak_dbfs']),
                       'masteredPeakDbfs': float(mastered[k]['peak_dbfs']),
                       'rmsLiftDb': round(gain(k, 'rms_dbfs'), 2)}
                for k in raw if not k[0].isdigit()},
    'peakCeilingDbfs': round(20 * __import__('math').log10(29204 / 32768), 2),
    'sourceRails': sum(int(r['rails']) for r in mastered.values()),
}
(out / 'receipt.json').write_text(json.dumps(receipt, indent=2) + '\n')
print(json.dumps(receipt, indent=2))
