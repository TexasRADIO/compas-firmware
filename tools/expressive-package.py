"""Create the offline 1.4 review delivery only from matching, passing receipts."""
import argparse,base64,hashlib,json,shutil,subprocess,zipfile
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__);p.add_argument('output',type=Path);p.add_argument('--foundation',action='store_true');a=p.parse_args()
prefix='foundation-qualified' if a.foundation else 'native-qualified'
root=Path(__file__).resolve().parents[1];build=root/'build';out=a.output.resolve()
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def read(p):return json.loads(p.read_text())
def git(*args):return subprocess.check_output(['git',*args],cwd=root,text=True).strip()
assert not git('status','--porcelain'),'Commit source and handover before packaging'
assert not out.exists(),'Use a fresh delivery directory'
resources={lang:read(build/f'{prefix}-{lang}/resources.json') for lang in ['en','es']}
checks={}
for lang,r in resources.items():
 assert not git('diff',r['nativeSourceCommit'],'HEAD','--','board','src','web','tools/board-target.sh')
 checks[lang]={}
 for case in ['maximum','edit','dry','usb']+(['drive','store'] if a.foundation else []):
  c=read(build/f'{prefix}-{lang}-{case}/receipt.json');assert c['imageSHA256']==r['xipSHA256']
  if case not in ['usb','store']:
   if a.foundation:assert c['language']==(lang=='es')
   assert c['displayPassed'] and c['flashUnchanged'] and c['maxPaintPassMs']<=20 and c['peakIrqUs']<=2000
   assert not any(c[k] for k in ['deadlineMisses','lateHalves','shedBlocks'])
   if case!='dry':assert c['clips']==0
  elif case=='usb':assert len(c['checks'])==(9 if a.foundation else 7) and c['checks']['editor-playing']['crcVerified']
  else:assert all(c['checks'][chip]['futureJournalPreserved'] and c['checks'][chip]['rebootRecall'] for chip in ['p25q80','uc25hq80'])
  checks[lang][case]=c
assert 'STAND-IN check passed' in (build/('foundation-tests.log' if a.foundation else 'expressive-tests-final.log')).read_text()
assert '15846 byte cuts' in (build/('foundation-host.log' if a.foundation else 'cps7-real-final.log')).read_text()
assert all(not r['changed'] for r in read(build/'expressive-pixel-parity.json').values())
assert '38 grooves: complete DMA audio identical' in (build/('foundation-audio-parity.log' if a.foundation else 'expressive-audio-parity-final.log')).read_text()
wasm=build/'board/browser-board.wasm'
assert read(build/'expressive-listening/RECEIPT.json')['wasmSHA256']==sha(wasm)
encoded=base64.b64encode(wasm.read_bytes()).decode()
for lang in ['en','es']:
 assert encoded in (build/f'Compas-1.4-Review-{lang}.html').read_text()
out.mkdir(parents=True)
def copy(src,dest):
 dest.parent.mkdir(parents=True,exist_ok=True)
 if src.is_dir():shutil.copytree(src,dest)
 else:shutil.copy2(src,dest)
for lang in ['en','es']:
 copy(build/f'Compas-1.4-Review-{lang}.html',out/f'player/Compas-1.4-Review-{lang}.html')
 copy(build/f'{prefix}-{lang}',out/f'native/{lang}')
 for case in checks[lang]:copy(build/f'{prefix}-{lang}-{case}',out/f'evidence/{lang}/{case}')
copy(build/'board/browser-board.wasm',out/'player/browser-board.wasm')
copy(build/'expressive-listening',out/'listening')
host_files=['cps7-real-final.log','expressive-tests-final.log','expressive-real-board-final.log',
 'expressive-audio-parity-final.log','expressive-pixel-parity.json','expressive-pixel-parity.log','expressive-browser-build.log',
 'expressive-browser-final.log','expressive-screen-final.log','expressive-conductor-final.log']
if a.foundation:
 host_files=['foundation-host.log','foundation-tests.log','foundation-real-board.log',
  'foundation-audio-parity.log','expressive-pixel-parity.json','foundation-pixel-parity.log',
  'foundation-browser-build.log','foundation-expressive-browser.log','foundation-expressive-screen.log',
  'foundation-expressive-conductor.log','foundation-kumbia-kit.log','foundation-kumbia-level.log',
  'foundation-listening.log','foundation-target-en.log','foundation-target-es.log']
for name in host_files:
 copy(build/name,out/f'evidence/host/{name}')
screen_files=['timing-panel-en.ppm','timing-panel-es.ppm']
if not a.foundation:screen_files+=['compas-14-browser-es-boot.png','compas-14-browser-es-controls.png']
for name in screen_files:
 copy(build/name,out/f'screens/{name}')
for name in ['COMPAS-1.4-EXPRESSIVE-PROPOSAL.md','EXPRESSIVE-CONTROLS.md','CPS7-FORMAT.md','EDITOR-14-SEMANTICS.md','REVIEW-1.4-HANDOVER.md']:
 copy(root/'docs'/name,out/'docs'/name)
for name in ['LICENSING.md','LICENSE','BUILDING.md','DEVELOPMENT-STATE.md']:copy(root/name,out/'docs'/name)
if a.foundation:
 copy(root/'docs/FOUNDATION-APPLICABILITY.md',out/'docs/FOUNDATION-APPLICABILITY.md')
 copy(root/'research/foundation-20261202',out/'research/foundation-20261202')
# Rejected development receipts remain visible; do not confuse them with the
# final pin. They explain the redraw fixes without shipping every scratch dump.
for name in ['native-initial-maximum','native-final-es-maximum','native-header-es-maximum','native-ready-es-maximum']:
 src=build/name/'receipt.json'
 if src.exists():copy(src,out/f'evidence/superseded/{name}.json')
if a.foundation:
 for case in ['maximum','edit']:
  copy(build/f'foundation-before-batching-en-{case}/receipt.json',out/f'evidence/superseded/foundation-before-batching-en-{case}.json')
 for name in ['receipt.json','trace.json']:
  copy(build/'foundation-trace-en-edit'/name,out/f'evidence/superseded/foundation-trace-{name}')
source=out/'source';source.mkdir()
subprocess.run(['git','archive','--format=tar.gz','--prefix=compas-1.4/','-o',str(source/'compas-1.4-source.tar.gz'),'HEAD'],cwd=root,check=True)
subprocess.run(['git','bundle','create',str(source/'compas-1.4-source.bundle'),'HEAD'],cwd=root,check=True)
(source/'commits.txt').write_text(git('log','--oneline','71a671a..HEAD')+'\n')
aggregate={}
for lang in ['en','es']:
 runs=[checks[lang][c] for c in ['maximum','edit','dry']+(['drive'] if a.foundation else [])]
 aggregate[lang]={'peakIrqUs':max(r['peakIrqUs'] for r in runs),'maxPaintPassMs':max(r['maxPaintPassMs'] for r in runs),
  'display':{gate:{key:max(r['display'][gate][key] for r in runs) for key in ['computeMs','transferMs','completeMs','pixels']} for gate in ['R1','R2','R3']}}
manifest={'status':'OFFLINE REVIEW ONLY — not released or installed','sourceCommit':git('rev-parse','HEAD'),
 'branch':git('branch','--show-current'),'baselineRelease':'compas-v1.3','baselineSource':'c89ab66a33767908492a1b5069346ff73bc8f9a4',
 'resources':resources,'measuredMaxima':aggregate,'browserWasmSHA256':sha(out/'player/browser-board.wasm'),
 'measurementScope':'Pinned fm1-live 0.5.1 FM1_STRICT native emulator; compute/transfer/complete maxima may belong to different updates and overlap',
 'physicalDeviceTouched':False,'publicationPerformed':False,'installablePackageIncluded':False,
 'sharedFoundation':{'included':a.foundation,'ledger':'docs/FOUNDATION-APPLICABILITY.md' if a.foundation else None},
 'features':['recorded 727 offsets','reversible Tighten','fixed grace-stroke flams','bounded CPS7 persistence','v3 portable shows','bilingual timing UI','opt-in Editor14 semantic state'],
 'limits':['128 edited hits across the whole show','727 timing supports 16/32 steps; compound arrangement role editing remains 24/48','fixed 16ms/55% grace','no external-clock follower or SPP seeking','public website Editor unchanged','physical/audio-interface/musician qualification not performed'],
 'files':{str(f.relative_to(out)):{'bytes':f.stat().st_size,'sha256':sha(f)} for f in sorted(out.rglob('*')) if f.is_file()}}
(out/'MANIFEST.json').write_text(json.dumps(manifest,indent=2,ensure_ascii=False)+'\n')
lines=['# Compás 1.4 — offline review package','',
 'Start with **START-HERE.html**, or open either self-contained player in `player/`.',
 'Click PLAY to enable audio. English and Spanish are the same instrument; Language / Idioma switches live.',
 'The native ELF/XIP files are emulator review artifacts, not installer packages. Nothing was installed or published.','',
 f'Source: `{manifest["sourceCommit"]}` on `{manifest["branch"]}`.','',
 '| Measurement | English | Spanish |','| --- | ---: | ---: |']
for title,fn in [('Audio IRQ peak (µs)',lambda l:f'{aggregate[l]["peakIrqUs"]:.3f}'),
 ('R1 compute / transfer / complete (ms)',lambda l:' / '.join(f'{aggregate[l]["display"]["R1"][k]:.3f}' for k in ['computeMs','transferMs','completeMs'])),
 ('R2 complete (ms)',lambda l:f'{aggregate[l]["display"]["R2"]["completeMs"]:.3f}'),
 ('R3 compute / transfer / complete (ms)',lambda l:' / '.join(f'{aggregate[l]["display"]["R3"][k]:.3f}' for k in ['computeMs','transferMs','completeMs'])),
 ('Application bytes / free',lambda l:f'{resources[l]["appBytes"]:,} / {resources[l]["freeAppBytes"]:,}')]:lines.append(f'| {title} | {fn("en")} | {fn("es")} |')
lines+=['','Audio deadline 2,901.333 µs; review peak limit 2,000 µs. No missed/late callbacks or safety shedding; effects-loaded clipping count is zero.',
 'R1/R2/R3 are instruction-timed emulator figures. Columns retain independent maxima, so they are not additive. Full-page R3 remains close to its 120 ms limit; keep this gate on later edits.','',
 'Read `docs/REVIEW-1.4-HANDOVER.md` for controls, reproduction and remaining boundaries.',
 '`listening/` contains four authored eight-second examples and matching editable `.cpshow` files. They are control demonstrations, not new regional source studies.',
 '`source/` contains a complete Git bundle and source archive, including the real licensed input banks/BSP. The JieLi compiler and native emulator are external tools; their pins are retained in the build evidence.',
 '`evidence/` contains accepted final runs and clearly separated rejected development receipts. See `MANIFEST.json` and `SHA256SUMS` for exact pins.','']
(out/'README.md').write_text('\n'.join(lines))
players=' '.join(f'<a class="button" href="player/Compas-1.4-Review-{lang}.html">{label}</a>' for lang,label in [('en','Play in English'),('es','Tocar en español')])
audio=''.join(f'<section><h3>{title}</h3><audio controls preload="none" src="listening/{name}.wav"></audio> <a href="listening/{name}.cpshow" download>Editable show</a></section>' for name,title in [('loose','Original placement'),('half-tight','50% Tighten'),('grid','100% Tighten'),('loose-flams','Original placement + flams')])
(out/'START-HERE.html').write_text('<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>Compás 1.4 · Offline review</title><style>body{background:#100b17;color:#fff8ec;font:18px system-ui;max-width:900px;margin:3em auto;padding:0 20px}h1{color:#ffe600}a{color:#43ff91}.button{display:inline-block;background:#ffe600;color:#100b17;padding:14px 20px;margin:8px 12px 8px 0;text-decoration:none;font-weight:700}section{border-top:1px solid #59435f;padding:10px 0}audio{max-width:100%}</style><h1>Compás 1.4</h1><p>Offline expressive-performance review. Nothing installed or published.</p>'+players+'<p>727: SEQ cycles pads → steps → timing. In timing mode: K1 sound, K2 step, K3 early/late, K4 Tighten; SCL adds a flam. The supplementary controls offer the same edits.</p><p>128 edited hits per saved show. The 727 timing grid is 16/32 steps; existing 6/8 and 12/8 arrangements keep their role editor.</p><h2>Hear the difference</h2><p>The same authored conga exercise over Cumbia Coast. Master 70, no added effects. These are WASM renders, not physical recordings.</p>'+audio+'<p><a href="README.md">Build and measurement summary</a> · <a href="docs/REVIEW-1.4-HANDOVER.md">Review handover</a> · <a href="MANIFEST.json">Exact manifest</a></p></html>')
# Hash every final file (including the manifest and landing page), then verify
# the ZIP contents against those bytes. ZIP is outside the directory it packs.
sums={str(f.relative_to(out)):sha(f) for f in sorted(out.rglob('*')) if f.is_file()}
(out/'SHA256SUMS').write_text(''.join(f'{digest}  {name}\n' for name,digest in sums.items()))
archive=out.parent/(out.name+'.zip');assert not archive.exists()
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
 for f in sorted(out.rglob('*')):
  if f.is_file():z.write(f,str(Path(out.name)/f.relative_to(out)))
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 for name,digest in sums.items():assert hashlib.sha256(z.read(str(Path(out.name)/name))).hexdigest()==digest
print(json.dumps({'folder':str(out),'zip':str(archive),'zipSHA256':sha(archive),'filesVerified':len(sums),'sourceCommit':manifest['sourceCommit']},indent=2))
