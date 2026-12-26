"""Bounded 1.4 workload on a pinned headless emulator; virtual flash only.

Requires tests/board-timing-native-fixture.c output and an official CPS7 build.
This is an emulator measurement, not physical or analogue qualification.
"""
import argparse, hashlib, json, os, re, struct, subprocess
from pathlib import Path

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('emulator',type=Path)
p.add_argument('--case',choices=('dry','maximum','edit','drive','synth','ring'),default='maximum')
p.add_argument('--retained',type=Path,help='Use a retained .xip and its matching .sections prefix')
p.add_argument('--out',type=Path,required=True)
a=p.parse_args();root=Path(__file__).resolve().parents[1];board=root/'build/board'
emu=a.emulator.resolve();sha=lambda path:hashlib.sha256(path.read_bytes()).hexdigest()
assert sha(emu)=='58e4d6b12d70d4e3f8a3cb692fc86939899ff125570cc4b6f296a4732242f56e'
out=a.out.resolve();out.mkdir(parents=True,exist_ok=False)
if a.retained:
    image=a.retained.resolve()
    sections=image.with_suffix('.sections').read_text()
else:
    subprocess.run(['python3',str(root/'tools/board-emu.py'),str(board),'store','prepare'],check=True)
    image=board/'emu-store.xip'
    sections=(board/'compas-store.sections').read_text()
image_hash=sha(image)
def symbol(name):return int(re.search(r'^([0-9a-f]+).*\s'+name+r'$',sections,re.M)[1],16)-0x1c00000
seed=(root/'build/timing-native-flash.bin').read_bytes();flash=out/'flash.bin';flash.write_bytes(seed)
def tap(t,key):return [f'{t}:{key}',f'{t+70}:{key}^']
keys=['900:pot:1023']
if a.case!='dry':
    keys+=tap(1500,2)+tap(1800,2)
    keys += [f'{2100+i*80+enc*4}:e{enc}:+1' for i in range(130) for enc in (2,3,4,5)]
    for i in range(10):keys+=tap(12900+i*200,1)
    keys+=tap(15200,5)+tap(15500,5)+tap(15800,2)
keys+=tap(17000,8)+tap(17300,13)+tap(17600,12)
if a.case in ('synth','ring'):
    keys+=tap(18000,1)
    for i,sound in enumerate((0,2,5,7)):
        keys+=tap(18400+600*i,14+sound)+tap(18700+600*i,0)
    for i in range(60):
        for enc in (2,3,4,5):
            delta='-1' if a.case=='ring' and enc==5 else '+1'
            keys.append(f'{21000+i*80+enc*4}:e{enc}:{delta}')
    for t in range(26200,28200,200):
        for sound in (0,3,5,7):keys+=tap(t,14+sound)
if a.case=='edit':
    keys+=tap(18100,11)+tap(18400,11)
    keys += [f'{19000+i*100}:e4:{1 if i%2 else -1}' for i in range(50)]
    keys += [f'{19030+i*100}:e5:+1' for i in range(50)]
    keys += [f'{19060+i*300}:e3:+1' for i in range(16)]
    keys+=tap(24500,3)
if a.case=='drive':
    keys+=['18500:e0:+1'] # 727 -> Kumbia; the underlying rack keeps playing
    keys += [f'{19000+i*120}:e2:{-100 if i%2==0 else 100}' for i in range(31)]
    keys+=['25500:e2:-100'] # settled endpoint after the rapid quadrature bursts
keys=sorted(keys,key=lambda k:int(k.split(':',1)[0]));script=','.join(keys)
(out/'panel.txt').write_text(script+'\n')
env={k:v for k,v in os.environ.items() if not k.startswith('FM1_')}
env.update(FM1_STRICT='1',FM1_NO_PLAY='1',FM1_BENCH_KEYS=script,
           FM1_DUMPRAM=str(out/'ram.bin'),FM1_BENCH_PANEL=str(out/'panel.ppm'))
with (out/'bench.log').open('w') as log:
    subprocess.run([str(emu),'--bin',str(image),'--entry','0x02000120','--midi','none',
                    '--flash',str(flash),'--usb','--bench','28500'],cwd=out,env=env,
                   stdout=log,stderr=subprocess.STDOUT,check=True,timeout=300)
assert sha(image)==image_hash
ram=(out/'ram.bin').read_bytes();stats=struct.unpack_from('<11I',ram,symbol('board_stats'))
v=ram[symbol('view'):symbol('view')+88];take=ram[symbol('active_take'):symbol('active_take')+402]
fx_size=int(re.search(r'^[0-9a-f]+.*\s([0-9a-f]+)\s+fx$',sections,re.M)[1],16)
fx=list(ram[symbol('fx')+fx_size-12:symbol('fx')+fx_size-7])
d=struct.unpack_from('<12I',ram,symbol('compas_display_stats'))
receipt={'scope':'FM1_STRICT instruction-timed emulator, no physical device',
 'case':a.case,'emulatorSHA256':sha(emu),'imageSHA256':image_hash,
 'language':ram[symbol('panel_lang')],'page':ram[symbol('panel')],
 'fixtureSHA256':hashlib.sha256(seed).hexdigest(),'panelSHA256':hashlib.sha256(script.encode()).hexdigest(),
 'playing':bool(v[0]),'bpm':v[6],'feel':v[7],'master':v[12],'rackMode':v[68],
 'kumbiaMode':v[78],'takeCount':take[1],'tighten':take[2],'fx':fx,
 'callbacks':stats[0],'peakIrqUs':stats[9]/24,'deadlineUs':128*544/24,
 'deadlineMisses':stats[2],'lateHalves':stats[3],'clips':stats[4],'shedBlocks':stats[10],
 'stackWatermarkBytes':struct.unpack_from('<I',ram,symbol('compas_supervisor_watermark'))[0],
 'maxPaintPassMs':struct.unpack_from('<I',ram,symbol('compas_foreground_paint_ticks'))[0]/24000,
 'flashUnchanged':flash.read_bytes()==seed,
 'displayPassed':0<d[0]<=96000 and 0<d[2]<=288000 and 0<d[3]<=6000 and
                 0<d[6]<=960000 and 0<d[8]<=960000 and 0<d[10]<=2880000 and 0<d[11]<=57600,
 'display':{key:{'computeMs':d[i]/24000,'transferMs':d[i+1]/24000,
                 'completeMs':d[i+2]/24000,'pixels':d[i+3]} for key,i in [('R1',0),('R2',4),('R3',8)]}}
if re.search(r'\scompas_display_r3_meta$',sections,re.M):
    meta=struct.unpack_from('<4I',ram,symbol('compas_display_r3_meta'))
    regions=struct.unpack_from('<32I',ram,symbol('compas_display_r3_regions'))
    receipt['trace']={'r3StartMs':meta[0]/24000,'r3EndMs':meta[1]/24000,
                      'page':meta[2],'playing':bool(meta[3]),
                      'regions':{str(i):n for i,n in enumerate(regions) if n}}
if a.case in ('synth','ring'):
    receipt['drums']=list(ram[symbol('drum_knobs'):symbol('drum_knobs')+5])
(out/'receipt.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(receipt,indent=2))
assert receipt['playing'] and receipt['bpm']==180 and receipt['master']==100
assert receipt['takeCount']==128 and receipt['flashUnchanged']
assert receipt['rackMode']==1
assert stats[0]>1000 and not stats[2] and not stats[3] and not stats[10]
assert stats[9]/24<=2000,'2 ms review headroom exceeded; retain receipt and profile'
assert fx==([0,0,2,0,35] if a.case=='dry' else [100,100,5,100,90]),fx
if a.case!='dry':assert not stats[4] and receipt['kumbiaMode']==1
if a.case=='drive':assert ram[symbol('panel')]==7 and v[79]==0 and not ram[symbol('kumbia_drive_live')]
assert receipt['displayPassed'],'Display budget exceeded; retain receipt and trace'
assert receipt['maxPaintPassMs']<=20,'Foreground paint pass exceeded 20 ms'

if a.case in ('synth','ring'):assert receipt['drums']==[15,100,100,100,0 if a.case=='ring' else 100],receipt['drums']
