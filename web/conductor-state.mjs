// Versioned Compás semantic extension. Values come from the audio owner;
// catalog text is decoration, never a source of meter or transport state.
function conductorState(bytes) {
  if(!(bytes instanceof Uint8Array) || bytes.length!==18 || bytes[0]!==1)
    throw Error('Unsupported Compás conductor state; use a matching review player.');
  const [version,flags,numerator,denominator,unit,pulse,pulses,part,nextPart,laneKind,lane,bar,step,steps,energy,nextEnergy,score,study]=bytes;
  if(flags>7 || !numerator || ![4,8].includes(denominator) || ![1,2].includes(unit) ||
     !pulses || pulses>8 || pulse>=pulses || part>6 || nextPart>6 || laneKind>2 ||
     (laneKind===0 && lane>=6) || (laneKind===1 && lane>=15) || (laneKind===2 && lane!==255) ||
     !steps || steps>48 || step>=steps || energy>2 || nextEnergy>3 ||
     Boolean(flags&1)!==Boolean(score)) throw Error('Invalid Compás conductor state.');
  return {version,score,study,playing:!!(flags&2),countIn:!!(flags&4),meter:`${numerator}/${denominator}`,
    unit:unit===2?'dotted-quarter':'quarter',pulse:pulse+1,pulses,part,nextPart,
    laneKind,lane,bar:bar+1,step:step+1,steps,energy,nextEnergy};
}
export {conductorState};
