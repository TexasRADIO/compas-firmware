"""Compare actual real-bank screens with the expressive feature disabled/enabled.

Do not compare a Hanan/real-bank build to the stand-in golden catalog.
Never rewrites the checked-in golden files.
"""
import json,os,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[1];os.chdir(root)
exports='encoders boot input master audio snapshot snapshot_size read_view splash draw set_buffer set_size lang'.split()
baseline=root/'build/expressive-baseline.wasm'
subprocess.run(['tools/wasm-clang.py','--target=wasm32','-fuse-ld=lld','-Oz','-std=c11',
 '-Wall','-Wextra','-Werror','-Wno-unused-function','-ffreestanding','-fno-builtin','-nostdlib',
 '-DCOMPAS_BOARD','-DCOMPAS_EMU_STORE','-DCOMPAS_HANAN','-Iboard','-Isrc','-Ibuild','-Ibuild/board',
 '-Wl,--no-entry','-Wl,--strip-all','-Wl,-z,stack-size=8192',*[f'-Wl,--export=bench_{n}' for n in exports],
 'web/board-bench.c','src/engine.c','board/board.c','board/panel.c','board/piano.c','build/board/browser-bank.c','-o',str(baseline)],check=True)
results={}
for lang in ['en','es']:
 paths=[]
 for mode,wasm in [('baseline',baseline),('expressive',root/'build/board/browser-board.wasm')]:
  path=root/f'build/expressive-golden-{mode}-{lang}.json';paths.append(path)
  env=dict(os.environ,COMPAS_BOARD_WASM=str(wasm))
  subprocess.run(['node','tools/golden-frames.mjs',*(['--lang','es'] if lang=='es' else []),'--mask-timing-hint','--output',str(path)],env=env,check=True)
 before,after=[json.loads(p.read_text()) for p in paths]
 changes=[k for k in before if before[k]!=after[k]]
 results[lang]={'states':len(before),'changed':changes,'deliberateMask':'727 steps only: x4..231 y155..163, SEQ now leads to TIMING instead of PADS'}
(root/'build/expressive-pixel-parity.json').write_text(json.dumps(results,indent=2)+'\n')
print(json.dumps(results,indent=2))
assert not any(r['changed'] for r in results.values()),'Existing real-bank screens changed; inspect before accepting'
