import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {catalog,BUTTON,ENC} from './lib/bench.mjs';
import {preparedPayload} from '../web/set-payload.mjs';
import {conductorState} from '../web/conductor-state.mjs';
const module=await WebAssembly.compile(readFileSync('build/board/browser-board.wasm'));
let cases=0;
for(const item of catalog) {
  const b=new WebAssembly.Instance(module).exports;
  const payload=preparedPayload({format:1,songs:[{title:'SEMANTIC',study:item.id,bpm:180}]},catalog);
  new Uint8Array(b.memory.buffer,b.bench_set_buffer(),payload.length).set(payload);
  assert(b.bench_boot(1));
  const read=()=>conductorState(new Uint8Array(b.memory.buffer,b.bench_conductor(),18).slice());
  const audio=()=>{b.bench_audio();b.bench_read_view();return read();};
  const input=(buttons,keys=0)=>{b.bench_input(buttons,keys,0);audio();b.bench_input(0,0,0);return audio();};
  let s=audio();
  const compound=item.piano?item.id==='ma-teodora-1929':Array.isArray(item.meter);
  assert.equal(s.unit,compound?'dotted-quarter':'quarter',item.id);
  if(!item.piano)assert.equal(s.meter,compound?item.meter.join('/'):`${item.meter}/4`);
  assert.equal(s.score,item.piano??0);
  input(BUTTON.PLAY);
  for(let n=0;n<1200;n++) {s=audio();assert(s.pulse<=s.pulses && s.step<=s.steps,item.id);}
  input(BUTTON.PLAY);
  if(!item.piano) {
    input(BUTTON.PLAY);s=input(0,1<<12);assert.equal(s.nextPart,3,item.id);
    input(BUTTON.PLAY);
  }
  new Int32Array(b.memory.buffer,b.bench_encoders(),7)[ENC.SELECT]=3;
  s=input(0);assert.equal(s.laneKind,1);
  new Int32Array(b.memory.buffer,b.bench_encoders(),7)[ENC.K1]=14;
  s=input(0);assert.equal(s.lane,14);
  cases++;
}
for(const bytes of [new Uint8Array(17),new Uint8Array(18),Uint8Array.of(1,0,6,8,2,4,4,1,6,2,255,0,0,24,0,3,0,36)])
  assert.throws(()=>conductorState(bytes));
console.log(`Conductor: ${cases} real-bank grooves/scores, meter/pulse, playback bounds, queued parts, lane changes and malformed states pass.`);
