// Kumbia level occupies the former snapshot padding after its four controls.
const kitFromSnapshot=bytes=>(bytes.length===140 || (bytes.length===148 &&
  new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength).getUint32(140,true)===0x31545043)) ?
  Array.from(bytes.subarray(99,104)) : undefined;

class BoardAudio {
  constructor({module, preparedSet, preparedRhythms, preparedTiming, standbySong, startupHanan, kitSettings, language=0}, rate, publish) {
    this.rate=rate;
    this.publish=publish;
    this.module=module;
    this.master=0;
    this.kitSettings=kitSettings;
    this.language=language===1?1:0;
    this.use(this.newBoard(preparedSet,preparedRhythms,startupHanan,preparedTiming));
    if(standbySong) this.board.bench_cue(standbySong);
    this.frames=0;this.peak=0;
    this.dirty=true;
  }
  receive(m) {
    if(m.performance && this.board.bench_live) {
      const code=this.board.bench_live(...m.performance);
      if(code)this.publish({liveError:code});
    } else if(m.readForm && this.board.bench_form_read) {
      const n=this.board.bench_form_read();
      this.publish({form:new Uint8Array(this.board.memory.buffer,this.board.bench_form_buffer(),n).slice()});
    } else if(m.writeForm && this.board.bench_form_load) {
      if(m.writeForm.length>1028)return this.publish({liveError:5});
      new Uint8Array(this.board.memory.buffer,this.board.bench_form_buffer(),m.writeForm.length).set(m.writeForm);
      this.publish({formResult:this.board.bench_form_load(m.writeForm.length)});
    } else if(m.saveShow) {
      this.pendingShow=true;
    } else if (m.rhythmAction) {
      this.pendingRhythm=m;
    } else if (m.loadSet) {
      this.pendingSet={payload:m.loadSet,rhythms:m.loadRhythms,timing:m.loadTiming};
    } else if(m.language!==undefined) {
      if(m.language===0 || m.language===1) {this.language=m.language;this.board.bench_lang(this.language);}
    } else if(m.timingCommand) {
      const result=this.board.bench_timing_command?.(...m.timingCommand)??4;
      if(result)this.publish({timingResult:result});
    } else if(m.cueSong!==undefined) {
      const cueResult=this.board.bench_cue(m.cueSong);
      if(cueResult) this.publish({cueResult});
    } else if(m.master!==undefined) {
      this.master=m.master;
      this.board.bench_master(this.master);
    } else {
      if(m.encoder!==undefined) this.enc[m.encoder]=m.delta;
      this.board.bench_input(m.buttons,m.keys,m.time);
    }
    this.dirty=true;
  }
  newBoard(payload,rhythms,hanan=false,timing) {
    const board=new WebAssembly.Instance(this.module).exports;
    if (payload) {
      if (payload.length!==board.bench_set_size()) throw Error('Invalid prepared set length.');
      new Uint8Array(board.memory.buffer,board.bench_set_buffer(),payload.length).set(payload);
    }
    if(rhythms) {
      if(rhythms.length!==board.bench_rhythm_slots_size()) throw Error('Invalid show rhythms.');
      new Uint8Array(board.memory.buffer,board.bench_rhythm_slots_buffer(),rhythms.length).set(rhythms);
    }
    if(timing) {
      if(!board.bench_timing_size || timing.length!==board.bench_timing_size())throw Error('This player cannot load expressive timing.');
      new Uint8Array(board.memory.buffer,board.bench_timing_buffer(),timing.length).set(timing);
    }
    if (!board.bench_boot(Number(Boolean(payload))|(rhythms?2:0)|(hanan?4:0)|(timing?8:0))) throw Error('Invalid prepared set.');
    board.bench_lang(this.language);
    if(this.kitSettings) {
      board.bench_kit_restore?.(...this.kitSettings.slice(0,4));
      board.bench_kit_level?.(this.kitSettings[4]??100);
    }
    return board;
  }
  use(board) {
    this.board=board;
    // Older pinned WASMs use half-scale words. Never infer the format from
    // peaks, which depend on the song and master setting.
    const dacScale=board.bench_dac_scale?.()??128;
    if(dacScale!==128 && dacScale!==256) throw Error('Unsupported DAC word format.');
    this.dacFullScale=32768*dacScale;
    this.enc=new Int32Array(board.memory.buffer,board.bench_encoders(),7);
    this.sourceIndex=256;
    this.phase=0;
    this.primed=false;
    board.bench_master(this.master);
  }
  loadPending() {
    const {payload,rhythms,timing}=this.pendingSet;
    this.pendingSet=undefined;
    let loadResult='playing';
    if (!this.board.bench_playing()) {
      try {
        this.use(this.newBoard(payload,rhythms,false,timing));
        loadResult='loaded';
      } catch {
        loadResult='invalid';
      }
    }
    this.publish({loadResult});
    return loadResult==='loaded';
  }
  advanceSource() {
    this.left=this.nextLeft;
    this.right=this.nextRight;
    if(this.sourceIndex===256) {
      this.sourcePCM=new Int32Array(this.board.memory.buffer,this.board.bench_audio(),256);
      this.sourceIndex=0;
    }
    this.nextLeft=this.sourcePCM[this.sourceIndex++];
    this.nextRight=this.sourcePCM[this.sourceIndex++];
  }
  renderResampled(out) {
    if(!this.primed) {
      this.advanceSource();
      this.advanceSource();
      this.primed=true;
    }
    for(let i=0;i<out[0].length;++i) {
      const fraction=this.phase/this.rate;
      out[0][i]=(this.left+(this.nextLeft-this.left)*fraction)/this.dacFullScale;
      out[1][i]=(this.right+(this.nextRight-this.right)*fraction)/this.dacFullScale;
      this.phase+=44100;
      while(this.phase>=this.rate) {
        this.phase-=this.rate;
        this.advanceSource();
      }
    }
  }
  render(out) {
    if(this.rate!==44100) this.renderResampled(out);
    else for(let offset=0;offset<out[0].length;offset+=128) {
      const pcm=new Int32Array(this.board.memory.buffer,this.board.bench_audio(),256);
      for(let i=0;i<Math.min(128,out[0].length-offset);i++) {
        out[0][offset+i]=pcm[2*i]/this.dacFullScale;
        out[1][offset+i]=pcm[2*i+1]/this.dacFullScale;
      }
    }
    if (this.pendingSet) {
      // The old owner has serviced any preceding transport commands above.
      // Reject during playback and publish the new renderer only after boot.
      if (this.loadPending() && this.rate===44100) this.board.bench_audio();
      this.dirty=true;
    }
    if(this.pendingShow) {
      this.pendingShow=false;
      const showResult=this.board.bench_show_export();
      let showSet,showRhythms,showTiming;
      if(!showResult) {
        showSet=new Uint8Array(this.board.memory.buffer,this.board.bench_set_buffer(),this.board.bench_set_size()).slice();
        showRhythms=new Uint8Array(this.board.memory.buffer,this.board.bench_rhythm_slots_buffer(),this.board.bench_rhythm_slots_size()).slice();
        if(this.board.bench_timing_size)showTiming=new Uint8Array(this.board.memory.buffer,this.board.bench_timing_buffer(),this.board.bench_timing_size()).slice();
      }
      this.publish({showResult,showSet,showRhythms,showTiming},showSet?[showSet.buffer,showRhythms.buffer,...(showTiming?[showTiming.buffer]:[])]:[]);
      this.dirty=true;
    }
    if(this.pendingRhythm) {
      const request=this.pendingRhythm;
      this.pendingRhythm=undefined;
      const bytes=new Uint8Array(this.board.memory.buffer,this.board.bench_rhythm_buffer(),this.board.bench_rhythm_size());
      let rhythmResult=5, rhythmPayload;
      if(request.rhythmAction==='export') {
        rhythmResult=this.board.bench_rhythm_export();
        if(!rhythmResult) rhythmPayload=bytes.slice();
      } else if(request.rhythmAction==='import' && request.rhythmPayload?.length===bytes.length) {
        bytes.set(request.rhythmPayload);
        rhythmResult=this.board.bench_rhythm_import();
      }
      this.publish({rhythmResult,rhythmAction:request.rhythmAction,rhythmPayload},rhythmPayload?[rhythmPayload.buffer]:[]);
      this.dirty=true;
    }
    if(this.board.bench_live_view)for(let i=0;i<out[0].length;i++)
      this.peak=Math.max(this.peak,Math.abs(out[0][i]),Math.abs(out[1][i]));
    this.frames+=out[0].length;
    if(this.dirty || this.frames>=15*128) {
      this.dirty=false;
      this.frames=0;
      if (this.board.bench_pull_saved_set()) {
        const savedSet=new Uint8Array(this.board.memory.buffer,this.board.bench_set_buffer(),
                                     this.board.bench_set_size()).slice();
        this.publish({savedSet},[savedSet.buffer]);
      }
      this.board.bench_read_view();
      if(this.board.bench_take) {
        const take=new Uint8Array(this.board.memory.buffer,this.board.bench_take(),this.board.bench_timing_size()).slice();
        const takeState=this.board.bench_timing_state();this.language=takeState>>>26&1;
        const conductor=this.board.bench_conductor?new Uint8Array(this.board.memory.buffer,this.board.bench_conductor(),18).slice():undefined;
        const live=this.board.bench_live_view?new Uint8Array(this.board.memory.buffer,this.board.bench_live_view(),43).slice():undefined;
        const peak=this.peak;this.peak=0;
        this.publish({take,takeState,conductor,live,peak},conductor?[take.buffer,conductor.buffer]:[take.buffer]);
      }
      const state=new Uint8Array(this.board.memory.buffer,this.board.bench_snapshot(),
                                 this.board.bench_snapshot_size()).slice();
      this.kitSettings=kitFromSnapshot(state);
      this.publish(state,[state.buffer]);
    }
  }
}
