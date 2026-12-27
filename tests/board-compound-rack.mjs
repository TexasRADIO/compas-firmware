// The 727 step pages in 6/8 and 12/8: the playhead's small repaints must leave
// the same picture as a page drawn whole, and the browser must name twelve keys.
import assert from 'node:assert/strict';
import {bench,catalog,BUTTON as B,ENC as E,VIEW as V} from './lib/bench.mjs';
import {keyPresentation} from '../web/key-presentation.mjs';

// The page body, clear of the moving sign and knobs. On the pads page only the
// loop strip: a struck pad fades with the clock, not with the step.
const body=s=>s.frame().slice((s.snapshot()[18]?48:168)*240,196*240);
const songs=study=>[{title:'SEIS',study,bpm:96}];
const open=(study,live,{seq=1,bar=0,lang=0}={})=>{
  const s=bench(songs(study),{live,lang});
  s.input(B.REC);s.turn(E.K1,1);s.input(B.SEQ);
  for(const step of [0,3,6,11]) s.input(0,1<<step);
  s.input(B.OCT_UP);s.input(0,1<<2);s.input(B.OCT_DOWN);
  for(let i=1;i<seq;++i) s.input(B.SEQ);
  if(bar && s.snapshot()[18]) s.input(B.OCT_UP);
  return s;
};

for(const study of ['chilena-costa-chica-study','bembe-pusztai-12-8-study']) {
  const unit=study.startsWith('bembe')?2:1;
  for(const view of [{seq:1},{seq:1,bar:1},{seq:2},{seq:2,bar:1},{seq:3}]) {
    for(const target of [1,2,3,11*unit,12*unit,13*unit+1,24*unit-1]) {
      const reach=s=>{s.input(B.PLAY);s.until(v=>v[V.playing] && v[V.position]===target);
        for(let i=0;i<16;++i) s.audio();return s;};
      const live=reach(open(study,true,view)),whole=reach(open(study,false,view));
      live.frame();
      const a=body(live),b=body(whole);
      let different=0;for(let i=0;i<a.length;++i) different+=a[i]!==b[i];
      assert.equal(different,0,`${study} ${JSON.stringify(view)} position ${target}: ${different} stale pixels`);
    }
  }
  const s=open(study,false),keys=keyPresentation(s.snapshot(),catalog);
  assert.deepEqual(keys.keys.slice(0,16).map(k=>k.kind),[...Array(12).fill('step'),...Array(4).fill('unused')]);
  assert.deepEqual(keys.keys.slice(0,12).map(k=>k.on),[0,1,2,3,4,5,6,7,8,9,10,11].map(i=>[0,3,6,11].includes(i)));
  assert.match(keys.hint,/^First 12 keys: steps\./);
  s.input(B.OCT_UP);
  assert.deepEqual(keyPresentation(s.snapshot(),catalog).keys.filter(k=>k.on).map(k=>k.label),['15']);
}
console.log('Compound 727 pages: playhead repaints and twelve-key labels pass in 6/8 and 12/8.');
