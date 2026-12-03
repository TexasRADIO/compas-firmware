// Offline listening examples from the same real-bank WASM as the review player.
// This is an authored control demonstration, not a sourced regional pattern.
import assert from 'node:assert/strict';
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {createHash} from 'node:crypto';
import {serializeShow} from '../web/show-format.mjs';
const module=await WebAssembly.compile(readFileSync('build/board/browser-board.wasm'));
const {BoardAudio}=await import('data:text/javascript;base64,'+Buffer.from(readFileSync('web/board-audio.mjs','utf8')+'\nexport {BoardAudio};').toString('base64'));
const directory='build/expressive-listening';mkdirSync(directory,{recursive:true});
const receipts=[];
for(const [name,tighten,flam] of [['loose',0,0],['half-tight',50,0],['grid',100,0],['loose-flams',0,1]]) {
  const messages=[],owner=new BoardAudio({module},44100,m=>messages.push(m));
  const block=()=>{const out=[new Float32Array(128),new Float32Array(128)];owner.render(out);return out;};
  const command=(...timingCommand)=>{owner.receive({timingCommand});block();};
  block();owner.receive({master:70});block();
  command(3,3,0); // open high conga on the independent 727 layer
  for(const [i,step] of [0,6,8,14,16,22,24,30].entries()) {
    command(4,3,step);command(1,step,i%2?72:24);
    if(flam && (step===6 || step===22))command(2,step,1);
  }
  command(0,tighten,0);
  owner.receive({saveShow:true});block();
  const saved=messages.findLast(m=>m.showResult!==undefined);assert.equal(saved.showResult,0);
  writeFileSync(`${directory}/${name}.cpshow`,JSON.stringify(serializeShow(saved.showSet,saved.showRhythms,saved.showTiming),null,2)+'\n');
  owner.receive({buttons:1<<12,keys:0,time:0});block();owner.receive({buttons:0,keys:0,time:0});
  const frames=44100*8,pcm=Buffer.alloc(frames*4);let at=0,peak=0;
  while(at<frames) {
    const out=block();
    for(let i=0;i<128 && at<frames;i++,at++)for(let ch=0;ch<2;ch++) {
      peak=Math.max(peak,Math.abs(out[ch][i]));
      pcm.writeInt16LE(Math.round(Math.max(-1,Math.min(1,out[ch][i]))*32767),at*4+ch*2);
    }
  }
  assert(peak>0 && peak<1);
  const wav=Buffer.alloc(44);wav.write('RIFF');wav.writeUInt32LE(36+pcm.length,4);wav.write('WAVEfmt ',8);
  wav.writeUInt32LE(16,16);wav.writeUInt16LE(1,20);wav.writeUInt16LE(2,22);wav.writeUInt32LE(44100,24);
  wav.writeUInt32LE(176400,28);wav.writeUInt16LE(4,32);wav.writeUInt16LE(16,34);wav.write('data',36);wav.writeUInt32LE(pcm.length,40);
  const bytes=Buffer.concat([wav,pcm]);writeFileSync(`${directory}/${name}.wav`,bytes);
  receipts.push({name,tighten,flam:!!flam,frames,peak,sha256:createHash('sha256').update(bytes).digest('hex')});
}
assert.equal(new Set(receipts.map(r=>r.sha256)).size,4);
writeFileSync(`${directory}/RECEIPT.json`,JSON.stringify({scope:'WASM review listening renders, not physical recordings',description:'Factory Cumbia Coast with an authored open-conga timing exercise, master 70, no added effects',wasmSHA256:createHash('sha256').update(readFileSync('build/board/browser-board.wasm')).digest('hex'),examples:receipts},null,2)+'\n');
console.log('Four distinct eight-second listening WAVs and expressive .cpshow examples verified.');
