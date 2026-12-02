import assert from 'node:assert/strict';
import {writeFileSync} from 'node:fs';
import {bench,BUTTON,ENC,color} from './lib/bench.mjs';
for(const lang of [0,1]) {
  const b=bench([{title:'CUMBIA',study:'mx',bpm:120}],{lang});
  b.turn(ENC.SELECT,3);assert.equal(b.snapshot()[0],3);
  b.input(BUTTON.SEQ);assert.equal(b.snapshot()[18],1);
  b.turn(ENC.K1,14);b.input(0,1<<1);
  b.input(BUTTON.SEQ);assert.equal(b.snapshot()[18],2);
  b.input(0,1<<1);assert.equal(b.snapshot()[19],1);
  b.turn(ENC.K3,-24);b.turn(ENC.K4,37);b.input(BUTTON.SCL);
  assert.deepEqual(Array.from(b.snapshot().slice(-4)),[24,1,37,1]);
  const selected=b.pixels(33,115,27,2);assert(selected.every(p=>p===color(34,224,255)));
  // Flush each state before the next input: a full initial render must not
  // hide a missing incremental update on the first row of the step grid.
  b.input(0,1<<2);
  assert(b.pixels(62,115,27,2).every(p=>p===color(34,224,255)));
  assert(!b.pixels(33,115,27,2).includes(color(34,224,255)));
  b.input(0,1<<1);
  assert(b.pixels(33,115,27,2).every(p=>p===color(34,224,255)));
  assert(!b.pixels(62,115,27,2).includes(color(34,224,255)));
  const on=b.pixels(4,155,228,9);
  b.input(BUTTON.SCL);assert.notDeepEqual(b.pixels(4,155,228,9),on);
  b.input(BUTTON.SCL);assert.deepEqual(b.pixels(4,155,228,9),on);
  const frame=b.frame(),out=Buffer.alloc(frame.length*3);
  for(let i=0;i<frame.length;i++) {
    const p=frame[i];out[3*i]=(p>>11)*255/31;out[3*i+1]=(p>>5&63)*255/63;out[3*i+2]=(p&31)*255/31;
  }
  writeFileSync(`build/timing-panel-${lang?'es':'en'}.ppm`,Buffer.concat([Buffer.from('P6\n240 240\n255\n'),out]));
  b.input(BUTTON.SEQ);assert.equal(b.snapshot()[18],0);
  b.input(BUTTON.PLAY);
  for(let step=0;step<32;step++) {
    b.until(v=>v[0] && v[5]===step);
    const top=b.pixels(30,170,208,1),start=(step%16)*13;
    assert(top.slice(start,start+13).every(p=>p===color(255,248,236)));
    assert.equal(top.filter(p=>p===color(255,248,236)).length,13,'old playhead cleared');
  }
  b.input(BUTTON.PLAY);
  assert(!b.pixels(30,170,208,1).includes(color(255,248,236)));
}
console.log('Timing screen: EN/ES native panel flow, owner snapshot, selected-step marker and pad return pass.');
