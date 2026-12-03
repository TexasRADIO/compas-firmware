"""Native 1.4 Editor/USB compatibility, virtual flash only, pinned fm1-live 0.5.1."""
import argparse,hashlib,json,os,re,runpy,struct,subprocess,zlib
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__);p.add_argument('emulator',type=Path);p.add_argument('--out',type=Path,required=True);p.add_argument('--foundation',action='store_true')
a=p.parse_args();root=Path(__file__).resolve().parents[1];build=root/'build/board'
emu=a.emulator.resolve();sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
assert sha(emu)=='58e4d6b12d70d4e3f8a3cb692fc86939899ff125570cc4b6f296a4732242f56e'
wire=runpy.run_path(str(root/'tools/board-loader-emu.py'))
image=build/'emu-store.xip';image_hash=sha(image)
out=a.out.resolve();out.mkdir(parents=True,exist_ok=False)
sections=(build/'compas-store.sections').read_text()
def sym(name):return int(re.search(r'^([0-9a-f]+).*\s'+name+r'$',sections,re.M)[1],16)-0x1c00000
def ed(kind,seq,payload=b''):return bytes([0xf0,0,0x22,0x24,0x35,5,kind,seq>>7,seq&127])+bytes(payload)+b'\xf7'
def run(name,keys,sends,duration=4000,chip='p25q80'):
 d=out/name;d.mkdir();flash=d/'flash.bin';seed=b'\xff'*(1<<20);flash.write_bytes(seed)
 timeline=d/'usb.txt';timeline.write_text(';'.join(f'{t}:{m.hex()}' for t,m in sends))
 env={k:v for k,v in os.environ.items() if not k.startswith('FM1_')}
 env.update(FM1_STRICT='1',FM1_NO_PLAY='1',FM1_BENCH_KEYS=keys,FM1_DUMPRAM=str(d/'ram.bin'),FM1_USB_SEND='@'+str(timeline))
 with (d/'run.log').open('w') as log:
  subprocess.run([str(emu),'--bin',str(image),'--entry','0x02000120','--midi','none','--flash-chip',chip,'--flash',str(flash),'--usb','--shot',str(duration)],env=env,cwd=d,stdout=log,stderr=subprocess.STDOUT,check=True,timeout=180)
 log=(d/'run.log').read_text();ram=(d/'ram.bin').read_bytes()
 messages=[(int(t),bytes.fromhex(m)) for t,m in re.findall(r'\[\s*(\d+) ms\] usb in: +([0-9a-f ]+)',log)]
 assert flash.read_bytes()==seed and sha(image)==image_hash
 (d/'messages.json').write_text(json.dumps([{'ms':t,'hex':m.hex()} for t,m in messages],indent=2)+'\n')
 return ram,messages
query=[(1800,wire['frame'](0x11)),(2000,wire['frame'](0x11,b'\1'))]
checks={}
for name,keys,sends,normal,rom in [
 ('normal','',query,True,False),('safe','0:0,0:1',query,False,False),
 ('playing','1000:pot:900,1250:12,1340:12^',query+[(2200,wire['UPGRADE'])],True,False),
 ('direct-rom','0:0,0:1,0:12',[],False,True),
 ('normal-to-rom','',query+[(2200,bytes.fromhex('f02224357df7'))],True,True),
 ('safe-to-rom','0:0,0:1',query+[(2200,bytes.fromhex('f02224357df7'))],False,True)]:
 ram,msg=run(name,keys,sends)
 replies=[wire['decode'](m)[1].rstrip(b'\0').decode() for _,m in msg if m.startswith(b'\xf0') and not m.startswith(bytes.fromhex('f000222435'))]
 if sends:assert replies==['FM-1_922','FM-1_92210004'],(name,replies)
 callbacks=struct.unpack_from('<I',ram,sym('board_stats'))[0]
 assert (callbacks>0)==normal and ram[0x7fd80:0x7fd8f].startswith(b'usb_update_mode')==rom
 checks[name]={'callbacks':callbacks,'romMailbox':rom,'identity':replies,'flashUnchanged':True}

# Read-only snapshots during playback coexist with MIDI clock and updater identity.
# Switch legacy -> semantic -> legacy; malformed negotiation must be refused.
sends=query+[(2300,ed(1,1,[0])),(2500,ed(0x10,2)),(2700,ed(1,3,[0,1])),
 (2900,ed(0x10,4)),(3100,ed(1,5,[0,2])),(3300,ed(1,6,[0])),(3500,ed(0x10,7)),
 (3700,wire['frame'](0x11,b'\1'))]
ram,messages=run('editor-playing','1000:pot:1023,1150:e2:+120,1250:12,1340:12^',sends,4200)
editor=[m for _,m in messages if m.startswith(bytes.fromhex('f00022243505'))]
byseq=lambda seq:[m for m in editor if (m[7]<<7|m[8])==seq]
for seq,version in [(1,13),(3,14),(6,13)]:assert byseq(seq)[0][6]==2 and byseq(seq)[0][12]==version
assert byseq(5)[0][6]==0x31
def unpack(packed):
 data=bytearray()
 for at in range(0,len(packed),8):
  group=packed[at:at+8]
  for i,b in enumerate(group[1:]):data.append(b|((group[0]>>i&1)<<7))
 return data
for seq,size in [(2,42),(4,63),(7,42)]:
 m=next(m for m in byseq(seq) if m[6]==0x11);raw=unpack(m[13:-6])
 crc=0
 for n in m[-6:-1]:crc=crc<<7|n
 assert len(raw)==size and zlib.crc32(raw)==crc,(seq,len(raw))
 if seq==4:assert raw[42:46]==bytes([0x13,0,18,1])
stats=struct.unpack_from('<11I',ram,sym('board_stats'))
assert ram[sym('view')+6]==180 and ram[sym('view')]==1
clock=sum(m==b'\xf8' for _,m in messages);assert clock>100
assert not stats[2] and not stats[3]
assert any(m.startswith(bytes.fromhex('f00022243501')) for _,m in messages)
assert any(m.endswith(b'\xf7') and not m.startswith(bytes.fromhex('f000222435')) and wire['decode'](m)[1].rstrip(b'\0')==b'FM-1_92210004' for _,m in messages if m.startswith(b'\xf0'))
checks['editor-playing']={'legacyRawBytes':42,'semanticRawBytes':63,'crcVerified':True,'unknownVersionRefused':True,'bpm':180,'clockMessages':clock,'deadlineMisses':stats[2],'lateHalves':stats[3],'peakIrqUs':stats[9]/24,'flashUnchanged':True}
if a.foundation:
 ram,messages=run('new-chip','',query,chip='uc25hq80')
 assert ram[sym('usb_flash_ok')]==1
 assert any(b'FM-1_92210004' in wire['decode'](m)[1] for _,m in messages if m.startswith(b'\xf0') and not m.startswith(bytes.fromhex('f000222435')))
 checks['new-chip']={'chip':'UC25HQ80','updaterAdmitted':True,'flashUnchanged':True}
 begin=bytes([0,0,0,0,7,0,9]);setting=bytes([7,0,0x20,1,9,48]);commit=bytes([0,9])
 sends=[(1800,ed(1,1,[0])),(1900,ed(0x10,2,[0])),(2000,ed(0x20,3,begin)),
        (2100,ed(0x21,4,setting)),(7300,ed(0x23,5,commit)),
        (7500,ed(0x20,6,begin)),(7600,ed(0x24,7,commit)),(7700,ed(0x73,8,commit))]
 ram,messages=run('editor-validation','',sends,8200)
 replies={((m[7]<<7)|m[8]):m[6] for _,m in messages if m.startswith(bytes.fromhex('f00022243505'))}
 applied=int(re.search(r'#define BB_ED_MSG_APPLIED (0x[0-9A-Fa-f]+)u',(root/'board/editor_gen.h').read_text())[1],16)
 assert replies[2]==0x12 and replies[3]==0x30 and replies[4]==applied and replies[5]==0x31
 assert replies[6]==0x30 and replies[7]==0x30 and replies[8]==0x74
 baseline_bpm=(out/'normal/ram.bin').read_bytes()[sym('view')+6]
 assert baseline_bpm!=120 and ram[sym('view')+6]==baseline_bpm # timed-out edit never applies
 checks['editor-validation']={'timeoutRefused':True,'browserScopeAbortSettle':True,'flashUnchanged':True}
receipt={'scope':'Pinned native emulator only; no device access or package write','imageSHA256':image_hash,'emulatorSHA256':sha(emu),'checks':checks}
(out/'receipt.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(receipt,indent=2))
