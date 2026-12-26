/* Single-groove rehearsal. The audio owner timestamps actual arrivals.
 * One frame per half-phrase, up to 64 two-bar phrases. No flash writes.
 * Privately versioned separately from CPS7. */
enum { LIVE_FREE, LIVE_LEARN, LIVE_FOLLOW, LIVE_HOLD, LIVE_NEXT, LIVE_SALUDO,
       LIVE_PASS, LIVE_UNDO, LIVE_STAGE };
enum { FORM_CAP=128, FORM_HEAD=4, FRAME_SIZE=8, FORM_BYTES=FORM_HEAD+FRAME_SIZE*FORM_CAP };
static struct {
    uint8_t data[FORM_BYTES]; /* schema, study, length, initial tempo */
    uint8_t mode, index, hold, advance, full, saludo, stage, override;
    uint8_t strikes[RACK_SOUNDS];
    int32_t gain;
} live;
static struct {
    uint8_t armed, valid, lane, sequence, rhythm, origin, dirty, collision;
    uint32_t hits, accents, captured;
    uint8_t timing[CPS7_TIMING_BYTES];
} pass;
unsigned board_drum_setting(unsigned index)
{
    return index<DRUM_CONTROLS ? drum_knobs[index] : 0;
}
static void live_stop(void)
{
    live.mode=live.hold=live.advance=live.saludo=live.override=0;
    if(pass.armed==2)record_armed=0;
    pass.armed=0;
}
static void live_init(void)
{
    for(unsigned i=0;i<RACK_SOUNDS;i++)live.strikes[i]=0;
    live_stop();live.data[0]=1;live.data[1]=live.data[2]=live.data[3]=0;
    live.index=live.full=live.stage=0;live.gain=256;
    pass.valid=pass.collision=0;
}
static void live_leave(void)
{
    live_stop();pass.valid=pass.collision=0;
}
static void pass_restore(void)
{
    rack_pattern[pass.lane]=pass.hits;
    rack_pattern_accents[pass.lane]=pass.accents;
    record_pending[pass.lane]=0;
    for(unsigned i=0;i<CPS7_TIMING_BYTES;i++)active_take[i]=pass.timing[i];
    rack_sequence=pass.sequence;board_rhythm_only=rack_sequence==2;
    active_rhythm=pass.rhythm;rhythm_origin=pass.origin;edited=pass.dirty;
    compas_schedule_clear(&expressive_schedule);
    pass.valid=pass.armed=record_armed=0;
}
static void pass_boundary(void)
{
    if(pass.armed==2) { record_armed=pass.armed=0;return; }
    if(!pass.armed)return;
    pass.lane=rack_sequence_sound;
    pass.hits=rack_pattern[pass.lane];pass.accents=rack_pattern_accents[pass.lane];
    pass.sequence=rack_sequence;pass.rhythm=active_rhythm;pass.origin=rhythm_origin;
    pass.dirty=edited;pass.captured=0;pass.collision=0;
    for(unsigned i=0;i<CPS7_TIMING_BYTES;i++)pass.timing[i]=active_take[i];
    pass.valid=record_armed=1;pass.armed=2;
}
/* Ease all output down continuously, and leave a rhythmic landmark
 * above the other backing attacks. Never add an event or unmute a lane. */
unsigned board_saludo_velocity(unsigned study,unsigned role,unsigned value)
{
    if(!live.saludo)return value;
    unsigned anchor;
    switch(study){
    case 10: case 11: case 16: case 17: case 23: case 24: case 25: case 37:
        anchor=1;break; /* scraper, llamador, bell */
    case 4: case 36: anchor=2;break;
    case 26: anchor=3;break;
    default: anchor=0;break; /* includes son clave */
    }
    return role==anchor?value:(value*9u+8u)/16u;
}
enum { FORM_STAGE=8, FORM_FILL=16 };
static void play_bar(unsigned index)
{
    const uint8_t *p=live.data+FORM_HEAD+index*FRAME_SIZE;
    live.index=(uint8_t)index;
    active_part=p[0]&7u;
    live.stage=!!(p[0]&FORM_STAGE);
    if((p[0]&FORM_FILL) && !cp_status(CP_FILL_STATE))cp_command(CP_FILL,0,0);
    if(!live.override)cp_board_section(p[1]);
    overlays=p[2];
    for(unsigned k=0;k<DRUM_CONTROLS;k++) drum_knobs[k]=p[3+k];
}
static unsigned live_action(unsigned action,unsigned value)
{
    if(board_piano_selected)return CP_NO_ROLE;
    if(action==LIVE_LEARN && (queued_song<SET_SLOTS || queued_groove<BOARD_GROOVE_PRESETS))return CP_BUSY;
    switch(action) {
    case LIVE_FREE: live.mode=live.hold=live.advance=live.override=0;return CP_OK;
    case LIVE_LEARN: case LIVE_FOLLOW:
        if(cp_status(CP_PLAYING))return CP_STOP_FIRST;
        if(action==LIVE_LEARN) {
            live.data[1]=(uint8_t)cp_status(CP_STUDY_ID);
            live.data[2]=0;live.data[3]=(uint8_t)cp_status(CP_TEMPO);
        } else {
            if(!live.data[2] || live.data[1]!=cp_status(CP_STUDY_ID))return CP_RANGE;
            cp_command(CP_BPM,live.data[3],0);
        }
        live.mode=(uint8_t)action;live.full=live.hold=live.advance=live.index=live.override=0;
        /* Companion starts transport only if the rehearsal was accepted. */
        if(value) return apply((BoardCommand){CP_START,0,0});
        return CP_OK;
    case LIVE_HOLD: case LIVE_NEXT:
        if(live.mode!=LIVE_FOLLOW || !cp_status(CP_PLAYING) || active_part==PART_END)return CP_BUSY;
        if(action==LIVE_HOLD) {live.hold^=1;live.advance=0;}
        else {live.hold=0;live.advance=1;}
        return CP_OK;
    case LIVE_SALUDO: live.saludo=value!=0;return CP_OK;
    case LIVE_STAGE: live.stage=value!=0;return CP_OK;
    case LIVE_PASS:
        if(pass.armed) {pass.armed=record_armed=0;return CP_OK;}
        if(value>=RACK_SOUNDS || record_armed || queued_rhythm<BOARD_RHYTHM_PATTERNS)return CP_BUSY;
        rack_sequence_sound=(uint8_t)value;
        pass.armed=1;pass.collision=0;
        return CP_OK;
    case LIVE_UNDO:
        if(!pass.valid || record_armed || pass.armed)return CP_BUSY;
        pass_restore();return CP_OK;
    }
    return CP_RANGE;
}
/* Called before triggers, including step zero after a count-in. */
void board_live_step(unsigned step,unsigned steps)
{
    if(!step && pass.armed)pass_boundary();
    if(live.mode==LIVE_LEARN && step==steps-4u && cp_status(CP_FILL_STATE)==2 && live.data[2])
        live.data[FORM_HEAD+live.index*FRAME_SIZE]|=FORM_FILL;
    if(!live.mode || (step && step!=steps/2u))return;
    if(live.mode==LIVE_LEARN) {
        if(live.data[2]==FORM_CAP) {live.full=1;live.mode=0;return;}
        live.index=live.data[2]++;
        uint8_t *p=live.data+FORM_HEAD+live.index*FRAME_SIZE;
        p[0]=active_part|(live.stage?FORM_STAGE:0);p[1]=(uint8_t)cp_status(CP_ACTIVE);p[2]=overlays;
        for(unsigned k=0;k<DRUM_CONTROLS;k++)p[3+k]=drum_knobs[k];
    } else if(step && live.index+1u<live.data[2])play_bar(live.index+1u);
    else if(!step)play_bar(live.index);
}
/* Called after manual destinations are resolved, before the new downbeat. */
static unsigned live_boundary(void)
{
    if(live.mode!=LIVE_FOLLOW)return 0;
    unsigned i=live.index&~1u;
    if(!live.hold) i+=2;
    if(live.advance) {
        while(i<live.data[2] && (live.data[FORM_HEAD+i*FRAME_SIZE]&7u)==active_part)i+=2;
        live.advance=0;
    }
    if(i>=live.data[2]) {
        live_stop();cp_command(CP_STOP,0,0);active_part=PART_VERSE_A;
        return 1;
    }
    live.index=(uint8_t)i;
    return 0;
}
unsigned board_form_read(uint8_t *out)
{
    unsigned n=FORM_HEAD+live.data[2]*FRAME_SIZE;
    for(unsigned i=0;i<n;i++)out[i]=live.data[i];
    return n;
}
unsigned board_form_load(const uint8_t *p,unsigned n)
{
    if(cp_status(CP_PLAYING) || live.mode || queued)return CP_BUSY;
    if(n<FORM_HEAD || p[0]!=1 || p[1]>=BOARD_GROOVE_PRESETS || !p[2] || p[2]>FORM_CAP ||
       n!=FORM_HEAD+p[2]*FRAME_SIZE || p[3]<60 || p[3]>180)return CP_BAD_PROJECT;
    for(unsigned i=FORM_HEAD;i<n;i+=FRAME_SIZE) {
        if((p[i]&7u)>PART_NONE || (p[i]&~31u) || ((p[i]&FORM_FILL) && !(((i-FORM_HEAD)/FRAME_SIZE)&1u)) || p[i+1]>2 || p[i+2]>15 || p[i+3]>15)return CP_BAD_PROJECT;
        for(unsigned j=4;j<FRAME_SIZE;j++)if(p[i+j]>100)return CP_BAD_PROJECT;
    }
    for(unsigned i=0;i<n;i++)live.data[i]=p[i];
    live.index=live.full=0;
    return CP_OK;
}
void board_live_status(uint8_t *out)
{
    const uint8_t t[]={live.mode,live.index,live.data[2],live.hold,live.advance,
        live.full,live.saludo,live.stage,pass.armed,pass.valid,pass.collision,live.data[1],
        drum_knobs[0],drum_knobs[1],drum_knobs[2],drum_knobs[3],drum_knobs[4],
        active_part,queued_part,overlays,rack_sequence_sound};
    for(unsigned i=0;i<sizeof t;i++)out[i]=t[i];
    for(unsigned i=0;i<RACK_SOUNDS;i++)out[24+i]=live.strikes[i];
    out[39]=queued_groove;out[40]=next_bar;out[41]=edited;
    out[42]=(uint8_t)cp_status(CP_TEMPO);
}

/* Original stage orchestrations. Keep the documented patterns intact.
 * Every cue selects existing attacks. Never manufacture a note, bass pitch
 * or flam. A bit names one of the six study roles, in score.json order. */
unsigned board_stage_event(unsigned study,unsigned role,unsigned step,unsigned steps,unsigned hit)
{
    if(!live.stage || !hit || active_part==PART_NONE)return hit;
    static const struct {uint8_t study,opening,answer,breaks,cut;} parts[]={
        {2,  7,23, 3,4}, /* Salsa: clave stays under the bell handoff. */
        {4, 13,45, 9,4}, /* Tejano: save the snare for the reply. */
        {6,  7,39, 5,4}, /* Son: hold back conga until the response. */
        {10, 3,39, 3,4}, /* CDMX: kick and scraper under the dedication. */
        {11, 7,51, 3,8}, /* MTY: leave a gap around the chord cue. */
        {16,11,43, 3,4}, /* Puebla: let the keyboard answer. */
        {17, 3,47, 3,4}, /* Wepa: preserve both unequal bars. */
        {23,18,30,18,4},{24,18,46,18,4},{25,18,54,18,4},
        {26,32,32,32,4}, /* Trova: guitar comes back over the bass. */
        {36, 2,39, 2,6}, /* Chilena: strum anchors the opening and break. */
        {37, 2, 2, 2,6}  /* Bembé: block answers the bell in bar two. */
    };
    for(unsigned i=0;i<sizeof parts/sizeof *parts;i++)if(parts[i].study==study) {
        unsigned bit=1u<<role;
        if(active_part==PART_END && step>=steps-parts[i].cut) {
            if((study==2 || study==6) && role==0)return hit;
            return step==steps-parts[i].cut?hit:0;
        }
        if(active_part==PART_BREAK && !(parts[i].breaks&bit))return 0;
        if(step<steps/2u) {
            if(active_part==PART_INTRO && !(parts[i].opening&bit))return 0;
            if(active_part==PART_VERSE_B && !(parts[i].answer&bit))return 0;
        }
        break;
    }
    return hit;
}
