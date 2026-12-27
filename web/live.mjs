// Companion for the audio-owned performance state. No independent beat clock.
function liveMessage(m){return liveUI.receive(m)}
function liveDraw(v,c,peak){liveUI.draw(v,c,peak)}
const liveUI=(()=>{
  const tr=reviewText, root=$('live'), all=q=>Array.from(root.querySelectorAll(q));
  const text=(id,value)=>{if($(id).textContent!==value)$(id).textContent=value};
  const feedback=(en,es)=>text('live-feedback',tr(en,es));
  const press=(el,on)=>el.setAttribute('aria-pressed',String(!!on));
  const parts=[['Intro','Verse A','Verse B','Chorus','Break','End'],['Intro','Verso A','Verso B','Coro','Corte','Final']];
  const params=[['Tune','Body','Edge','Damp'],['Afina','Cuerpo','Ataque','Apaga']];
  const layers=[['Conga','Maracas','Timbale','Bell'],['Conga','Maracas','Timbal','Campana']];
  const models=all('[data-family]'),energy=all('[data-energy]');
  let view,conductor,lang=-1,lastPad=3,held=false,midiHold=false;
  const study=$('live-study'),tempo=$('live-tempo'),meter=$('form-meter');
  const reduced=matchMedia('(prefers-reduced-motion: reduce)');
  const motion=(el,ms)=>{
    if(!el.animate||reduced.matches||document.hidden)return;
    el.getAnimations().forEach(a=>a.cancel());
    el.animate([.76,1.12,.94,1.035,1].map((scale,i)=>({transform:'scale('+scale+')',offset:[0,.20,.42,.66,1][i]})),{duration:ms,easing:'ease-out'});
  };
  function button(parent,action){
    const b=document.createElement('button');b.type='button';b.onclick=action;$(parent).append(b);return b;
  }
  async function post(m){
    try{
      if(!node||openingAudio)await enable();
      if(!node)throw Error(tr('Tap PLAY to enable audio.','Pulsa PLAY para activar el audio.'));
      if(audio.state==='suspended')await audio.resume();
      node.port.postMessage(m);
    }catch(e){text('live-feedback',e.message)}
  }
  const send=(k,a=0,b=0)=>post({performance:[k,a,b]});
  function action(a,b=0){return send(2,a,b)}
  const ask=()=>!view[2]||confirm(tr('Replace the current rehearsal?','¿Reemplazar el ensayo actual?'));
  function start(mode){
    if(view[22]||view[23])return feedback('Stop on a groove first.','Primero detén la banda y elige un ritmo.');
    if(mode===1&&!ask())return;
    if(mode===2&&(!view[2]||view[11]!==view[21]))return text('live-feedback',view[2]?tr('Choose ','Elige ')+liveStudies[view[11]]:tr('Learn a form first.','Primero ensaya la forma.'));
    text('live-feedback','');action(mode,1);
  }
  const pilots=new Set([2,4,6,10,11,16,17,23,24,25,26,36,37]);
  liveStudies.forEach((s,i)=>study.add(new Option(String(i+1).padStart(2,'0')+' · '+s+(pilots.has(i)?' ★':''),i)));
  study.onchange=()=>{
    if(view[41]&&!confirm(tr('Discard unsaved groove edits?','¿Descartar cambios sin guardar?'))){study.value=view[21];return}
    send(5,+study.value);
  };
  tempo.onchange=()=>{if(tempo.checkValidity()&&tempo.value)send(10,+tempo.value);else tempo.value=view[42]};
  $('lang-live').onclick=()=>{$('review-language').value=1-reviewLanguage;$('review-language').onchange();draw(view,conductor)};
  $('live-stage').onclick=()=>action(8,!view[7]?1:0);
  const partKeys=parts[0].map((_,i)=>button('live-parts',e=>send(0,i,e.detail===2?1:0)));
  const layerKeys=layers[0].map((_,i)=>button('layers',()=>send(9,i)));
  energy.forEach((b,i)=>b.onclick=()=>send(1,i));
  $('learn').onclick=()=>start(1);$('follow').onclick=()=>start(2);
  $('free').onclick=()=>action(0);$('vamp').onclick=()=>action(3);$('next-section').onclick=()=>action(4);
  $('live-fill').onclick=()=>send(6);
  const talk=$('saludo');
  function duck(on,midi=false){
    const before=held||midiHold;
    if(midi)midiHold=on;else held=on;
    if(before!==(held||midiHold))action(5,held||midiHold?1:0);
  }
  talk.onpointerdown=e=>{talk.setPointerCapture(e.pointerId);duck(true)};
  talk.onlostpointercapture=talk.onpointerup=talk.onpointercancel=()=>duck(false);
  talk.onkeydown=e=>{if([' ','Enter'].includes(e.key)){e.preventDefault();duck(true)}};
  talk.onkeyup=()=>duck(false);
  talk.onblur=()=>duck(false);
  window.addEventListener('blur',()=>duck(false));
  models.forEach(b=>b.onclick=()=>send(3,0,view[12]^(+b.dataset.family)));
  $('live-original').onclick=()=>send(3,0,0);
  const knobs=params[0].map((_,i)=>{
    const l=document.createElement('label'),k=document.createElement('input');
    l.innerHTML='<span></span><output></output>';k.type='range';k.min=0;k.max=100;
    l.append(k);$('drum-knobs').append(l);
    let raf;
    k.oninput=()=>{l.children[1].value=k.value;cancelAnimationFrame(raf);raf=requestAnimationFrame(()=>send(3,1+i,+k.value))};
    return l;
  });
  // Family marks recoil on a real voice start. Shared envelopes never move labels.
  const paths=[
    'M5 11Q18 -2 31 11Q18 24 5 11ZM6 11L10 23Q18 29 26 23L30 11M21 17Q31 9 39 17L36 24Q31 28 26 24',
    'M9 7Q23 -2 36 7Q23 17 9 7ZM9 7Q8 17 15 28H30Q37 17 36 7M14 13L16 22M31 13L29 22',
    'M5 14Q22 7 39 14Q22 22 5 14ZM5 14V23Q22 31 39 23V14M10 2L29 13M36 2L18 13',
    'M3 21L11 5H16L18 24ZM24 24L29 2H34L41 20ZM16 8Q22 3 28 8M4 25L17 28M26 28L41 24',
    'M5 7H27V23H5ZM27 14H41V17H27M10 7V23M15 7V23M20 7V23',
    'M12 22L16 15C27 15 28 4 20 3S6 9 13 13L8 20ZM27 27L30 19C41 19 42 8 34 7S21 13 27 17L23 25Z',
    'M4 12H37V19H4ZM25 12V7H30V12M36 8L41 4M38 15H43M36 22L41 26',
    'M6 4Q4 26 20 26Q35 25 38 6M12 5L13 14M18 8V19M24 9V20M30 7V16',
    'M22 2L25 11L38 15L25 18L22 28L19 18L6 15L19 11ZM35 3V9M32 6H38'
  ];
  const pads=takeSounds[0].map((_,i)=>{
    const b=button('live-pads',e=>{if(!e.detail)hit(i)});
    const family=[0,0,1,1,1,2,2,3,3,4,5,6,6,7,8][i];
    b.style.setProperty('--stripe',['#ff8b47','#ff5493','#ffdd37','#4ddcf7','#c4e56c','#79f2cc','#b9a2ff','#ff854b','#d191ff'][family]);
    b.innerHTML='<svg class="glyph" aria-hidden="true" viewBox="0 0 44 30"><path d="'+paths[family]+'"/></svg><span></span>';
    b.onpointerdown=e=>{if(e.button===0)hit(i)};
    return b;
  });
  function hit(i,v=0){lastPad=i;send(4,i,v)}
  $('pass').onclick=()=>action(6,lastPad);$('undo-pass').onclick=()=>action(7);
  $('save-form').onclick=()=>{
    if(!view[2]||view[0]===1)return feedback('Finish a rehearsal first.','Primero termina el ensayo.');
    post({readForm:true});
  };
  $('open-form').onchange=async e=>{
    const f=e.target.files[0];e.target.value='';if(!f||!ask())return;
    try{
      if(f.size>8192)throw Error();
      const {format,version,frames}=JSON.parse(await f.text());
      if(format!=='compas-form'||version!==1||!Array.isArray(frames)||frames.length>1028||!frames.every(x=>Number.isInteger(x)&&x>=0&&x<=255))throw Error();
      post({writeForm:Uint8Array.from(frames)});
    }catch{feedback('Invalid form file.','Archivo de ensayo inválido.')}
  };
  function receive(m){
    if(m?.form){
      const data=JSON.stringify({format:'compas-form',version:1,frames:Array.from(m.form)});
      const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([data],{type:'application/json'}));
      a.download='Compas-'+(m.form[1]+1)+'.cpform';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000);
    }else if(m?.formResult!==undefined){
      if(m.formResult)feedback('Stop first or check the file.','Detén la banda o revisa el archivo.');
      else feedback('Form open. Choose the indicated groove for Replay.','Ensayo abierto. Elige el ritmo indicado para repetirlo.');
    }else if(m?.liveError)feedback('Command busy. Try again.','Ocupado. Intenta de nuevo.');
    else return false;
    return true;
  }
  let input,access;
  const selector=$('midi-input'),down=new Set();
  function detach(){if(input)input.onmidimessage=null;input=null;down.clear();duck(false,true)}
  selector.onchange=()=>{
    detach();input=access.inputs.get(selector.value);if(!input)return;
    input.onmidimessage=({data:[s,n,v]})=>{
      if(s===0x99&&v&&n>=36&&n<=50)return hit(n-36,v);
      if(s!==0xb9||n<80||n>84)return;
      if(n===84)return duck(v>=64,true);
      if(v<64){down.delete(n);return}
      if(down.has(n))return;down.add(n);
      [()=>action(4),()=>action(3),()=>send(6),()=>send(0,5)][n-80]();
    };
  };
  function list(){
    const id=input?.id;selector.replaceChildren(new Option(tr('No input','Sin entrada'),''));
    for(const m of access.inputs.values())if(m.state!=='disconnected')selector.add(new Option(m.name,m.id));
    if(id&&access.inputs.get(id)?.state==='connected')selector.value=id;else detach();
    selector.hidden=false;
  }
  $('live-midi').onclick=async()=>{
    try{access=await navigator.requestMIDIAccess({sysex:false});access.onstatechange=list;list();await enable()}
    catch{feedback('MIDI unavailable in this browser.','MIDI no disponible en este navegador.')}
  };
  const lights=$('marquee');
  function flashHead(c,v){
    const n=c[13]||32;
    if(lights.children.length!==n)lights.replaceChildren(...Array.from({length:n},()=>document.createElement('i')));
    const at=v[22]?c[12]%n:0;
    for(let i=0;i<n;i++){
      const d=(at-i+n)%n;
      lights.children[i].className=!v[22]?'':!d?'hot':c[14]===1&&d<3?'tail':'';
    }
  }
  let holdDb=-60,heldUntil=0,conductorLast=-1;
  function draw(v,c,peak=0){
    const old=view,changed=lang!==reviewLanguage;
    lang=reviewLanguage;view=v;conductor=c;
    const playing=v[22],current=c[7],next=v[18],ng=v[39];
    const names=setCatalog[v[21]]?.conductorParts;
    const p=names&&names[3]?.[0]!=='Chorus'?names.map(a=>lang&&a[0]==='Break'?'Corte':a[0]):parts[lang];
    if(!old||old[21]!==v[21]||old[23]!==v[23]||changed){
      partKeys.forEach((b,i)=>b.textContent=p[i]);
      $('live-stage').hidden=!!v[23]||!pilots.has(v[21]);
    }
    if(!old||old[23]!==v[23]){
      for(const b of [...partKeys,...layerKeys,...energy,...['learn','follow','vamp','next-section','pass','live-fill','saludo'].map($)])b.disabled=!!v[23];
    }
    $('vamp').disabled=$('next-section').disabled=v[0]!==2||!playing||v[17]===5;
    $('follow').disabled=!v[2]||!!playing||!!v[23];
    $('learn').disabled=!!playing||!!v[23];
    if(!old||old[22]!==playing||conductorLast!==c[12]||v[21]!==old[21])flashHead(c,v);
    conductorLast=c[12];
    const now=performance.now(),db=Math.max(-60,Math.round(20*Math.log10(peak||1e-6)));
    if(db>=holdDb||now>=heldUntil){holdDb=db;heldUntil=now+700}
    $('out-bars').style.setProperty('--cut',(-db*100/60)+'%');
    text('out-value',+$('master').value===0?tr('MUTED','SILENCIO'):(holdDb===-60?'—':holdDb)+' dBFS');
    text('grid-resolution',v[23]?tr('Use the score controls below.','Usa los controles de la partitura.'):
      c[3]===8?(c[2]===12?tr('727 · 12 eighths per bar','727 · 12 corcheas por compás'):tr('727 · 12 sixteenths per bar','727 · 12 semicorcheas por compás')):'');
    if(changed){
      all('[data-es]').forEach(el=>{el.dataset.en??=el.textContent;el.textContent=el.dataset[lang?'es':'en']});
      text('lang-live',tr('Español','English'));
      layerKeys.forEach((b,i)=>b.textContent=layers[lang][i]);
      pads.forEach((b,i)=>b.lastChild.textContent=takeSounds[lang][i]);
      knobs.forEach((l,i)=>l.firstChild.textContent=params[lang][i]);
    }
    if(!old||old[39]!==ng||old[21]!==v[21]||old[22]!==playing)study.value=ng<liveStudies.length?ng:v[21];
    if(document.activeElement!==tempo)tempo.value=v[42];
    text('live-now',v[23]?tr('Score','Partitura'):(c[1]&4)?String(c[5]+1):(p[current]||'—'));
    const n=c[6]||8,beat=c[5]%n,left=v[40]?Math.ceil(n/2)-beat%Math.ceil(n/2):n-beat;
    const waiting=next<6||ng<liveStudies.length||c[15]<3;
    const q=[liveStudies[ng]||p[next],energy[c[15]]?.textContent].filter(Boolean);
    text('live-queue',waiting?'→ '+q.join(' + ')+' · '+tr('IN ','EN ')+left:!playing?tr('READY','LISTO'):v[6]?'SALUDO':'');
    text('pulse',c[2]+'/'+c[3]+' · '+(c[4]===2?tr('dotted ♩','♩ con puntillo'):'♩'));
    const cones=$('cones');
    if(cones.children.length!==n)cones.replaceChildren(...Array.from({length:n},()=>document.createElement('i')));
    for(const [i,b] of Array.from(cones.children).entries()){
      const state=!playing?'':i===beat?'on':waiting&&i>beat&&i<beat+left?'wait':i<beat?'past':'';
      if(state==='on'&&!b.classList.contains('on'))motion(b,220);
      b.className='cone '+state+(i===n/2?' mid':'');
    }
    if(old&&old[17]!==v[17]&&playing)motion($('live-now'),360);
    partKeys.forEach((b,i)=>{b.setAttribute('aria-current',String(i===current));b.classList.toggle('queued',next===i)});
    energy.forEach((b,i)=>{press(b,c[14]===i);b.classList.toggle('queued',i===c[15])});
    layerKeys.forEach((b,i)=>press(b,v[19]&(1<<i)));
    models.forEach(b=>press(b,v[12]&+b.dataset.family));
    press($('live-original'),!v[12]);press($('live-stage'),v[7]);press(talk,v[6]);
    ['learn','follow','vamp','next-section'].forEach((id,i)=>press($(id),[v[0]===1,v[0]===2,v[3],v[4]][i]));
    knobs.forEach((l,i)=>{const k=l.lastChild;if(!k.matches(':active')&&+k.value!==v[13+i])k.value=v[13+i];l.children[1].value=k.value});
    pads.forEach((b,i)=>{
      b.classList.toggle('selected',i===(v[8]?v[20]:lastPad));
      if(old&&old[24+i]!==v[24+i]){
        motion(b.firstChild,640);b.classList.add('struck');clearTimeout(b.fade);
        b.fade=setTimeout(()=>b.classList.remove('struck'),115);
      }
    });
    press($('pass'),v[8]);$('undo-pass').disabled=!v[9]||!!v[8];
    text('pass-state',v[10]?tr('Pass rolled back · ','Toma anulada · ')+(v[10]===1?tr('two hits on one step','dos golpes en un paso'):tr('timing full','memoria llena')):v[8]===2?tr('Recording','Grabando'):v[8]?tr('Armed','Listo'):takeSounds[lang][lastPad]);
    if(meter.children.length!==v[2])meter.replaceChildren(...Array.from({length:v[2]},()=>document.createElement('i')));
    if(!old||old[1]!==v[1]||old[0]!==v[0]||old[2]!==v[2])Array.from(meter.children).forEach((b,i)=>b.classList.toggle('current',!!v[0]&&v[1]===i));
    text('form-count',v[2]?liveStudies[v[11]]+' · '+(v[0]?v[1]+1+'/':'')+v[2]+(v[2]===1?tr(' bar',' compás'):tr(' bars',' compases'))+(v[5]?tr(' · FULL',' · LLENO'):''):'');
  }
  draw(new Uint8Array(board.memory.buffer,board.bench_live_view(),43).slice(),new Uint8Array(board.memory.buffer,board.bench_conductor(),18).slice());
  return {draw,receive};
})();
