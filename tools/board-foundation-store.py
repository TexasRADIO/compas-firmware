"""Two-chip CPS7 save/reboot and future-format protection, virtual flash only."""
import argparse,hashlib,json,os,re,struct,subprocess,zlib
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__);p.add_argument('emulator',type=Path);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
root=Path(__file__).resolve().parents[1];b=root/'build/board';image=b/'emu-store.xip'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
assert sha(a.emulator)=='58e4d6b12d70d4e3f8a3cb692fc86939899ff125570cc4b6f296a4732242f56e'
out=a.out.resolve();out.mkdir(parents=True,exist_ok=False)
sections=(b/'compas-store.sections').read_text()
def sym(name):return int(re.search(r'^([0-9a-f]+).*\s'+name+r'$',sections,re.M)[1],16)-0x1c00000
def record(data,base):
 magic,gen,crc=struct.unpack_from('<4sII',data,base);payload=data[base+256:base+256+3815]
 return (gen,payload) if magic==b'CPS7' and zlib.crc32(struct.pack('<I',gen)+payload)==crc else None
def run(chip,name,seed,keys=''):
 d=out/chip/name;d.mkdir(parents=True);flash=d/'flash.bin';flash.write_bytes(seed)
 env={k:v for k,v in os.environ.items() if not k.startswith('FM1_')}
 env.update(FM1_STRICT='1',FM1_NO_PLAY='1',FM1_DUMPRAM=str(d/'ram.bin'),FM1_BENCH_KEYS=keys)
 with (d/'run.log').open('w') as log:
  subprocess.run([str(a.emulator),'--bin',str(image),'--entry','0x02000120','--flash-chip',chip,'--flash',str(flash),'--midi','none','--usb','--shot','3000'],cwd=d,env=env,stdout=log,stderr=subprocess.STDOUT,check=True,timeout=120)
 after=flash.read_bytes();ram=(d/'ram.bin').read_bytes()
 assert after[:0x91000]==seed[:0x91000] and after[0x93000:]==seed[0x93000:]
 assert not ram[sym('view')+14]
 return after,ram
checks={};keys='1500:e3:+1,1800:9,1890:9^'
for chip in ['p25q80','uc25hq80']:
 first,ram=run(chip,'save',b'\xff'*(1<<20),keys);one=record(first,0x91000);assert one and one[0]==1
 second,ram=run(chip,'save-again',first,keys);two=record(second,0x92000);assert two and two[0]==2
 assert two[1][27]==one[1][27]+1
 _,ram=run(chip,'reboot',second);assert ram[sym('view')+7]==two[1][27]
 future=bytearray(second);future[0x92000:0x92004]=b'CPS8'
 kept,ram=run(chip,'future-save-refused',bytes(future),keys)
 assert kept==future and ram[sym('view')+7]==one[1][27]+1
 assert ram[sym('view')+13]==11 # existing SAVED FOR SESSION result
 checks[chip]={'generations':[1,2],'rebootRecall':True,'futureJournalPreserved':True,'outsideJournalUnchanged':True}
r={'scope':'Native emulator virtual NOR only','imageSHA256':sha(image),'emulatorSHA256':sha(a.emulator),'checks':checks}
(out/'receipt.json').write_text(json.dumps(r,indent=2)+'\n');print(json.dumps(r,indent=2))
