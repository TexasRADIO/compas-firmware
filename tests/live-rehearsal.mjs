import {boardWasm} from './lib/bench.mjs';
import {readFileSync,writeFileSync} from 'node:fs';
import assert from 'node:assert/strict';
const {instance:{exports:b}}=await WebAssembly.instantiate(readFileSync(boardWasm));
const status=()=>new Uint8Array(b.memory.buffer,b.bench_live_view(),43).slice();
function send(k,a=0,v=0){assert.equal(b.bench_live(k,a,v),0);b.bench_audio()}
function start(lang){
  assert.equal(b.bench_boot(lang),1);
  b.bench_master(65);b.bench_audio();send(5,10);
  assert.equal(status()[21],10);
}
const sections=[0,1,1,2,3,4,2,5];
const dynamics=[0,0,0,1,0,2,1,0];
function journey(learn){
  let last=-1;
  for(let block=0;block<32000;block++){
    b.bench_audio();
    const v=status();
    if(!v[22])break;
    const bar=v[1],i=bar>>1;
    if(v[0]===(learn?1:2)&&v[2]&&bar!==last){
      assert.equal(bar,last+1);
      assert.equal(v[17],sections[i], 'part at bar '+bar);
      assert.equal(v[42],101);
      if(learn && (bar&1) && i+1<sections.length){
        send(0,sections[i+1]);send(1,dynamics[i+1]);
        if(i===2||i===5)send(6);
      }
      last=bar;
    }
  }
  assert.equal(status()[22],0);assert.equal(last,15);
}
start(0);send(10,101);send(2,8,1);send(3,0,2);
if(!(status()[19]&1))send(9,0);
send(0,0);send(2,1,1);
journey(true);
const n=b.bench_form_read();
const frames=Array.from(new Uint8Array(b.memory.buffer,b.bench_form_buffer(),n));
assert.deepEqual(frames.slice(0,4),[1,10,16,101]);
for(let bar=0;bar<16;bar++){
  const [part,energy,layers,mask]=frames.slice(4+8*bar);
  assert.equal(energy,dynamics[bar>>1]);assert.equal(part&8,8);
  assert.equal(!!(part&16),bar===5||bar===11);
  assert(layers&1);assert.equal(mask,2);
}
const json=JSON.stringify({format:'compas-form',version:1,frames});
start(1);
new Uint8Array(b.memory.buffer,b.bench_form_buffer(),n).set(JSON.parse(json).frames);
assert.equal(b.bench_form_load(n),0);
send(2,2,1);
journey(false);
writeFileSync('build/CDMX.cpform',json+'\n');
console.log('PASS CDMX · Learn EN → file → Replay ES, 16 bars, all six parts, synth conga, two fills and clean end.');
