import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {showPayload,serializeShow,reorderShow,showSongSlots} from '../web/show-format.mjs';
import {showToText} from '../web/show-text.mjs';
import {conductorState} from '../web/conductor-state.mjs';
const module=await WebAssembly.compile(readFileSync('build/board/browser-board.wasm'));
const {BoardAudio}=await import('data:text/javascript;base64,'+Buffer.from(readFileSync('web/board-audio.mjs','utf8')+'\nexport {BoardAudio};').toString('base64'));
const messages=[];
const owner=new BoardAudio({module},48000,message=>messages.push(message));
const block=()=>owner.render([new Float32Array(128),new Float32Array(128)]);
block();
assert.equal(conductorState(messages.findLast(m=>m.conductor).conductor).meter,'4/4');
owner.receive({language:1});block();
assert.equal(messages.findLast(m=>m.take).takeState>>>26&1,1);
const command=(...timingCommand)=>{owner.receive({timingCommand});block();};
command(3,14,0);command(4,14,1);command(1,1,24);command(2,1,1);command(0,37,0);
let active=messages.filter(m=>m.take).at(-1).take;
assert.equal(active[1],1);assert.equal(active[2],37);
owner.receive({saveShow:true});block();
const saved=messages.findLast(m=>m.showResult!==undefined);
assert.equal(saved.showResult,0);assert.equal(saved.showTiming[1],1);
const file=serializeShow(saved.showSet,saved.showRhythms,saved.showTiming);
assert.equal(file.version,3);
const restored=showPayload(JSON.parse(JSON.stringify(file)));
assert.deepEqual(restored.timing,saved.showTiming);
assert.throws(()=>showToText(restored),/preserve expressive timing/);
owner.receive({rhythmAction:'export'});block();
assert.equal(messages.findLast(m=>m.rhythmResult!==undefined).rhythmResult,5);

const clone=new BoardAudio({module,preparedSet:restored.payload,preparedRhythms:restored.rhythms,
                            preparedTiming:restored.timing,language:1},48000,()=>{});
clone.render([new Float32Array(128),new Float32Array(128)]);
assert.deepEqual(new Uint8Array(clone.board.memory.buffer,clone.board.bench_take(),402),active);
assert.equal(clone.board.bench_timing_state()>>>26&1,1);
assert.equal(clone.kitSettings.length,5,'CPT1 preserves the complete Kumbia settings snapshot');

// Ordering must move offsets, flams and Tighten together with the song.
const order=showSongSlots(restored.payload);[order[0],order[3]]=[order[3],order[0]];
const moved=showPayload(reorderShow(restored,order));
assert.equal(moved.timing[5],37);assert.equal(moved.timing[2],0);
const key=(moved.timing[18]|moved.timing[19]<<8)&8191;
assert.equal(Math.floor(key/480),3);
const movedOwner=new BoardAudio({module,preparedSet:moved.payload,preparedRhythms:moved.rhythms,
  preparedTiming:moved.timing,standbySong:3},44100,()=>{});
movedOwner.render([new Float32Array(128),new Float32Array(128)]);
assert.deepEqual(new Uint8Array(movedOwner.board.memory.buffer,movedOwner.board.bench_take(),402),active);
const bad=structuredClone(file);bad.timing[2]^=1;assert.throws(()=>showPayload(bad),/damaged/);
for(const mutate of [t=>t[1]=129,t=>t[2]=101,t=>t[20]|=0xe0,t=>t[21]=1]) {
  const timing=restored.timing.slice();mutate(timing);
  assert.throws(()=>serializeShow(restored.payload,restored.rhythms,timing));
}
// A new renderer is committed only after its full musical payload validates.
const current=owner.board;
const badTiming=restored.timing.slice();badTiming[1]=129;
owner.receive({loadSet:restored.payload,loadRhythms:restored.rhythms,loadTiming:badTiming});block();
assert.equal(owner.board,current);
assert.equal(messages.findLast(m=>m.loadResult).loadResult,'invalid');
const oldModule=await WebAssembly.compile(readFileSync('build/standin/browser-board.wasm'));
assert.throws(()=>new BoardAudio({module:oldModule,preparedSet:restored.payload,
  preparedRhythms:restored.rhythms,preparedTiming:restored.timing},44100,()=>{}),/cannot load expressive timing/);
console.log('Expressive browser: real WASM controls, v3 show export/import, timing-aware reorder, CRC checks, lossless-export refusal, atomic failed load pass.');
