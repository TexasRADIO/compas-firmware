import {bench,BUTTON as B,ENC as E,boardWasm} from './lib/bench.mjs';
import {readFileSync,writeFileSync} from 'node:fs';
import assert from 'node:assert/strict';
import {deflateSync,crc32} from 'node:zlib';
function screenshot(name,frame) {
  const pixels=Buffer.alloc(240*721);
  frame.forEach((v,i)=>{const j=1+Math.floor(i/240)*721+(i%240)*3;
    pixels[j]=v>>11<<3;pixels[j+1]=(v>>5&63)<<2;pixels[j+2]=(v&31)<<3;});
  function chunk(tag,data){const t=Buffer.from(tag),h=Buffer.alloc(4),c=Buffer.alloc(4);h.writeUInt32BE(data.length);c.writeUInt32BE(crc32(Buffer.concat([t,data])));return Buffer.concat([h,t,data,c])}
  writeFileSync('build/'+name+'.png',Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',Buffer.from('000000f0000000f00802000000','hex')),chunk('IDAT',deflateSync(pixels)),chunk('IEND',Buffer.alloc(0))]));
}
for(const lang of [0,1]) {
  const b=bench([{title:'CUMBIA',study:'mx',bpm:120}],{lang,live:true});
  b.turn(E.SELECT,3);b.input(0,8);b.wait(250);b.input(B.OCT_UP);
  assert.equal(b.snapshot()[19]>>7,1);
  const label=b.pixels(0,39,144,10);
  b.input(B.OCT_DOWN);
  assert.notDeepEqual(b.pixels(0,39,144,10),label);
  for(let i=0;i<4;i++){
    const footer=b.pixels(i*60,189,60,50);
    b.turn(E.K1+i,[11,28,-26,-14][i]);
    assert.notDeepEqual(b.pixels(i*60,189,60,50),footer);
  }
  b.input(0,8);
  const frames=[];
  for(const [step,ms] of [['attack',0],['return',75],['rest',90]]){
    b.wait(ms);frames.push(b.pixels(178,49,55,28));
    screenshot('rack-'+lang+'-'+step,b.frame());
  }
  assert.notDeepEqual(frames[0],frames[1]);assert.notDeepEqual(frames[1],frames[2]);
  b.input(B.SEQ);assert.equal(b.snapshot()[18],1);assert.equal(b.snapshot()[19]>>7,0);
}
const {instance:{exports:b}}=await WebAssembly.instantiate(readFileSync(boardWasm));
function pcm(sound,mask,edge=50,velocity=92){
  assert.equal(b.bench_boot(0),1);b.bench_master(95);b.bench_audio();
  for(const cmd of [[3,0,mask],[3,3,edge],[4,sound,velocity]])assert.equal(b.bench_live(...cmd),0);
  const samples=new Int32Array(256*30);
  for(let i=0;i<30;i++)samples.set(new Int32Array(b.memory.buffer,b.bench_audio(),256),256*i);
  assert(samples.some(x=>x!==0));return samples;
}
for(let i=0;i<15;i++){
  const dry=pcm(i,0),model=pcm(i,15);
  if(i<9){
    assert(!model.every((v,j)=>v===dry[j]));
    const bright=pcm(i,15,99);assert(!model.every((v,j)=>v===bright[j]));
  }else assert.deepEqual(model,dry);
  assert.deepEqual(pcm(i,0),dry);
}
console.log('PASS real WASM · EN/ES 727 sound page, four knob redraws, attack/rebound/rest, SEQ exit, 9 models sound different, 6 unmodelled sounds unchanged, all 15 originals recover.');

// An arrangement mask can accidentally silence the surviving BREAK lanes.
// Exercise the actual mixer through one half-phrase in every pilot and part.
function pilot(id,part,stage){
  assert.equal(b.bench_boot(0),1);b.bench_master(80);b.bench_audio();
  for(const cmd of [[5,id,0],[10,180,0],[2,8,stage],[0,part,0],[7,0,0]]){
    assert.equal(b.bench_live(...cmd),0);
    b.bench_audio();
  }
  let peak=0,sum=0;
  for(let j=0;j<(id===36?220:440);j++){
    const a=new Int32Array(b.memory.buffer,b.bench_audio(),256);
    for(let i=0;i<256;i++){peak=Math.max(peak,Math.abs(a[i]));sum+=Math.abs(a[i])}
  }
  return {peak,sum};
}
const gaps=[];
for(const id of [2,4,6,10,11,16,17,23,24,25,26,36,37]){
  let changed=false;
  for(let part=0;part<6;part++){
    const a=pilot(id,part,1),b=pilot(id,part,0);
    if(!a.peak)gaps.push([id,part]);
    if(a.sum!==b.sum)changed=true;
  }
  if(!changed)gaps.push([id,'no change']);
}
assert.deepEqual(gaps,[]);
console.log('PASS stage rehearsal · 13 pilots × 6 first bars audible and each pilot differs from the standard arrangement.');
