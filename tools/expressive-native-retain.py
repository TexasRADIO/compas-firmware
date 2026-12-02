"""Retain a qualified offline language build before the other language overwrites it."""
import argparse,hashlib,json,re,shutil,subprocess
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__);p.add_argument('language',choices=['en','es']);p.add_argument('--prefix',default='native-qualified');a=p.parse_args()
root=Path(__file__).resolve().parents[1];b=root/'build/board';d=root/f'build/{a.prefix}-{a.language}'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
image=b/'emu-store.xip';digest=sha(image)
for case in ['dry','maximum','edit','usb']:
 r=json.loads((root/f'build/{a.prefix}-{a.language}-{case}/receipt.json').read_text())
 assert r['imageSHA256']==digest
 if case!='usb':assert r['displayPassed'] and not any(r[k] for k in ['deadlineMisses','lateHalves','shedBlocks']) and r['peakIrqUs']<=2000
stack=json.loads(subprocess.check_output(['python3',str(root/'tools/board-stack.py'),str(b),'store']))
s=(b/'compas-store.sections').read_text();sizes={m[1]:int(m[2],16) for m in re.finditer(r'^\s+\d+ (\.[a-z_]+)\s+([0-9a-f]+)',s,re.M)}
app=image.stat().st_size-0x120;limit=0x91000-0x4000-0x120
assert app<=limit and sizes['.ram_text']<=24576 and sizes['.data']+sizes['.bss']<=73728 and sizes['.pool']<=368640
assert stack['foregroundCPathBytes']+stack['audioPathBytes']<=7936
d.mkdir(exist_ok=False)
for name in ['compas-store.elf','compas-store.map','compas-store.sections','compas-store.disassembly','emu-store.xip','link.log','toolchain.sha256']:shutil.copy2(b/name,d/name)
r={'scope':'Offline instruction-timed native review; not physical qualification','language':a.language,
 'nativeSourceCommit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip(),
 'appBytes':app,'appLimit':limit,'freeAppBytes':limit-app,
 'staticRamExcludingPool':sum(sizes[n] for n in ['.ram_text','.data','.bss','.noinit']),
 'sections':{n:sizes[n] for n in ['.text','.ram_text','.data','.bss','.pool','.noinit']},
 'limits':{'ramText':24576,'dataPlusBss':73728,'pool':368640,'userStack':24320,'supervisorStack':7936},
 'stack':stack,'conservativeCombinedStack':stack['foregroundCPathBytes']+stack['audioPathBytes'],
 'xipSHA256':digest}
(d/'resources.json').write_text(json.dumps(r,indent=2)+'\n');print(json.dumps(r,indent=2))
