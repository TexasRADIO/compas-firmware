// Version 2 wraps the 48-step-capable song payload plus sixteen
// rhythm/performance records. The native owner validates musical fields before
// replacing a show.
const showSlots = 16;
const songBytes = 86;
const legacySongBytes = 85;
const rhythmSlotBytes = 151;

function showCRC(set, rhythms, timing=[]) {
  let crc=0xffffffff;
  for(const bytes of [set,rhythms,timing]) for(const byte of bytes) {
    crc^=byte;
    for(let bit=0;bit<8;++bit) crc=(crc>>>1)^(crc&1?0xedb88320:0);
  }
  return (crc^0xffffffff)>>>0;
}
function showBytes(value,size) {
  if(!Array.isArray(value) || value.length!==size ||
     value.some(x=>!Number.isInteger(x) || x<0 || x>255))
    throw Error('Invalid show data.');
  return Uint8Array.from(value);
}
function crc32(bytes) {
  let crc=0xffffffff;
  for(const byte of bytes) { crc^=byte;for(let bit=0;bit<8;++bit) crc=(crc>>>1)^(crc&1?0xedb88320:0); }
  return (crc^0xffffffff)>>>0;
}
function migrateLegacySet(oldSet) {
  const set=new Uint8Array(showSlots*songBytes);
  for(let slot=0;slot<showSlots;++slot) {
    const old=oldSet.subarray(slot*legacySongBytes,(slot+1)*legacySongBytes);
    const song=set.subarray(slot*songBytes,(slot+1)*songBytes);
    song.set(old.subarray(0,19));
    if(!old[0]) continue;
    if(old[0]===127) continue;
    const source=old.subarray(19,74),project=song.subarray(19,81);
    project.set(source.subarray(0,21));project[4]=2;
    for(let role=0;role<6;++role) project.set(source.subarray(21+4*role,25+4*role),21+6*role);
    project[57]=source[45];
    new DataView(project.buffer,project.byteOffset,project.byteLength).setUint32(58,crc32(project.subarray(0,58)),true);
    for(let role=0;role<6;++role) song[81+(role>>1)]|=old[74+role]<<(4*(role&1));
    const options=old[80]|old[81]<<1|old[82]<<3|old[83]<<10|old[84]<<15;
    song[84]=options&255;song[85]=options>>8;
  }
  return set;
}
function showPayload(data) {
  if(!data || typeof data!=='object' ||
     Object.keys(data).sort().join(',')!==(data.version===3?'crc32,format,rhythms,set,timing,version':'crc32,format,rhythms,set,version') ||
     data.format!=='compas-show' || ![1,2,3].includes(data.version))
    throw Error('Unsupported show format.');
  const legacy=data.version===1;
  if(legacy!== (Array.isArray(data.set) && data.set.length===showSlots*legacySongBytes))
    throw Error('Show version and record layout disagree.');
  const original=showBytes(data.set,legacy?showSlots*legacySongBytes:showSlots*songBytes),rhythms=showBytes(data.rhythms,showSlots*rhythmSlotBytes);
  const timing=data.version===3?showBytes(data.timing,402):undefined;
  if(timing)validateShowTiming(timing,rhythms);
  if(!Number.isInteger(data.crc32) || data.crc32!==showCRC(original,rhythms,timing))
    throw Error('The show file is damaged.');
  const payload=legacy?migrateLegacySet(original):original;
  return timing?{payload,rhythms,timing}:{payload,rhythms};
}
function validateShowTiming(timing,rhythms) {
  if(timing[0]!==1 || timing[1]>128 || timing.subarray(2,18).some(v=>v>100))
    throw Error('Invalid show timing.');
  let previous=-1;
  for(let i=0;i<128;++i) {
    const at=18+3*i,word=timing[at]|timing[at+1]<<8|timing[at+2]<<16;
    if(i>=timing[1]) {if(word)throw Error('Invalid unused timing entry.');continue;}
    const key=word&8191,offset=(word>>>13)&127,slot=Math.floor(key/480),lane=Math.floor(key/32)%15,step=key%32;
    if(word>>>21 || key>=7680 || key<=previous || offset>96 || (offset===48 && !(word&(1<<20))))
      throw Error('Invalid timing event.');
    const base=slot*151;
    if(!rhythms[base] || step>=rhythms[base+4] || !(rhythms[base+16+lane*8+(step>>>3)]&(1<<(step&7))))
      throw Error('Timing refers to a missing hit.');
    previous=key;
  }
}
function serializeShow(set,rhythms,timing) {
  const legacy=bytes=>bytes.byteLength===showSlots*legacySongBytes;
  const data={format:'compas-show',version:legacy(set)?1:2,set:Array.from(set),rhythms:Array.from(rhythms),crc32:showCRC(set,rhythms)};
  const normalized=showPayload(data);
  const output={format:'compas-show',version:2,set:Array.from(normalized.payload),rhythms:Array.from(rhythms),
    crc32:showCRC(normalized.payload,rhythms)};
  if(timing) {
    output.version=3;output.timing=Array.from(timing);
    output.crc32=showCRC(normalized.payload,rhythms,timing);
  }
  showPayload(output);return output;
}
// A portable snapshot materializes every visible song and marks empty slots.
function showSongSlots(payload) {
  const slots=[];
  for(let slot=0;slot<showSlots;++slot) {
    const first=payload[slot*songBytes];
    if(!first) throw Error('Save this show on the instrument before reordering it.');
    if(first!==127) slots.push(slot);
  }
  if(!slots.length) throw Error('The show has no songs.');
  return slots;
}

function showSongTitle(payload, slot) {
  return decodeSongTitle(payload.subarray(slot*songBytes,slot*songBytes+18));
}
function decodeSongTitle(title) {
  const end=title.indexOf(0);
  return String.fromCharCode(...(end<0 ? title : title.subarray(0,end)))
    .replace(/[aeiounv]/g,char=>'ÁÉÍÓÚÑÜ'['aeiounv'.indexOf(char)]);
}

function reorderShow({payload,rhythms,timing}, order) {
  const slots=showSongSlots(payload);
  if(order.length!==slots.length || new Set(order).size!==slots.length ||
      !order.every(slot=>slots.includes(slot))) throw Error('Invalid song order.');
  const set=payload.slice(), parts=rhythms.slice();
  // Move the full pair, including edits unknown to the running-order editor.
  for(const [index,slot] of slots.entries()) {
    const from=order[index];
    set.set(payload.subarray(from*songBytes,(from+1)*songBytes),slot*songBytes);
    parts.set(rhythms.subarray(from*rhythmSlotBytes,(from+1)*rhythmSlotBytes),slot*rhythmSlotBytes);
  }
  let moved;
  if(timing) {
    moved=timing.slice();const mapping=new Map(order.map((from,i)=>[from,slots[i]]));
    for(const [from,to] of mapping)moved[2+to]=timing[2+from];
    const events=[];
    for(let i=0;i<timing[1];++i) {
      const at=18+3*i,word=timing[at]|timing[at+1]<<8|timing[at+2]<<16,key=word&8191;
      const slot=Math.floor(key/480),to=mapping.get(slot)??slot;
      events.push((word&~8191)|(to*480+key%480));
    }
    events.sort((a,b)=>(a&8191)-(b&8191));
    for(const [i,word] of events.entries())for(let b=0;b<3;++b)moved[18+3*i+b]=(word>>>(8*b))&255;
  }
  return serializeShow(set,parts,moved);
}

export {showPayload, serializeShow, showSongSlots, showSongTitle, reorderShow};
