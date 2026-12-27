/* The 727 grid in 6/8 and 12/8: playing, recording, the panel and saved shows. */
#define main legacy_store_test_main
#include "board-store.c"
#undef main
#include "panel.h"

enum { CHILENA=36, BEMBE=37, SOUND=14 };   /* 6/8 and 12/8 grooves of the bank */
static unsigned frames,hits;
static struct {unsigned frame,sound,gain;} trace[512];
void compas_timing_test_frame(void) { ++frames; }
void compas_timing_test_hit(unsigned sound,unsigned gain)
{ if(hits<512) {trace[hits].frame=frames;trace[hits].sound=sound;trace[hits].gain=gain;} ++hits; }

static unsigned unit(unsigned study) { return study==BEMBE?2:1; }
/* First frame at or after a grid step plus an offset in 1/96 of that step. */
static unsigned at(unsigned study,unsigned bpm,unsigned step,int offset)
{ return (unsigned)(((uint64_t)(step*96+offset)*unit(study)*44100*60+96*bpm*6-1)/(96*bpm*6)); }
static void until(unsigned frame) { while(frames<frame) assert(cp_render(1)==CP_OK); }
static void groove(unsigned study,unsigned bpm)
{
    board_init();put(BOARD_GROOVE_CUE,study,0);put(CP_BPM,bpm,0);
    assert(cp_status(CP_STUDY_ID)==study && cp_status(CP_STEP_COUNT)==24*unit(study));
    put(BOARD_SEQ_ENABLE,2,0);put(BOARD_SEQ_SELECT,SOUND,0);
}
static void start(void) { hits=frames=0;put(CP_START,0,0); }
static unsigned refused(unsigned command,unsigned a,unsigned b) { put(command,a,b);return board_view(0).result; }

static void playback(unsigned study)
{
    for(unsigned bpm=60;bpm<=180;bpm+=40) {
        /* Every step, on the grid, over the loop. */
        groove(study,bpm);
        for(unsigned step=0;step<24;++step) put(BOARD_SEQ_STEP,SOUND,step);
        start();until(at(study,bpm,49,0));
        assert(hits==49);
        for(unsigned i=0;i<hits;++i) assert(trace[i].frame==at(study,bpm,i,0));
        /* Every step again, each with its own offset, across both halves of a
         * 12/8 eighth and the wrap at step 24. */
        put(CP_STOP,0,0);
        for(unsigned step=0;step<24;++step) put(BOARD_HIT_OFFSET,step,(step*37u)%97u);
        start();until(at(study,bpm,49,0));
        unsigned seen=0;
        for(unsigned i=0;i<=49;++i) {
            int offset=(int)((i%24u*37u)%97u)-48;
            unsigned due=!i?0:at(study,bpm,i,offset);
            if(due>frames) continue;
            assert(seen<hits && trace[seen].frame==due);++seen;
        }
        assert(seen==hits);
        put(CP_STOP,0,0);put(BOARD_TIGHTEN,100,0);
        start();until(at(study,bpm,25,0));
        for(unsigned i=0;i<hits;++i) assert(trace[i].frame==at(study,bpm,i,0));
        /* A flam leads by 16 ms, or a quarter of the grid step if shorter. */
        groove(study,bpm);put(BOARD_SEQ_STEP,SOUND,5);put(BOARD_HIT_FLAM,5,1);
        start();until(at(study,bpm,7,0));
        unsigned step_frames=at(study,bpm,1,0),gap=step_frames/4<706?step_frames/4:706;
        assert(hits==2 && trace[1].frame==at(study,bpm,5,0));
        assert(trace[0].gain<trace[1].gain);
        assert(trace[1].frame-trace[0].frame+2>=gap && trace[1].frame-trace[0].frame<=gap+2);
    }
}

static void recording(unsigned study)
{
    static const int played[]={-40,-13,0,20,44};
    uint8_t take[CPS7_TIMING_BYTES];
    for(unsigned i=0;i<sizeof played/sizeof *played;++i) for(unsigned step=1;step<=24;step+=23) {
        /* Step 24 is the next loop's step 0, played at the end of this one. */
        if(step==24 && played[i]>=0) continue;
        groove(study,100);put(BOARD_REC,SOUND+1,0);start();
        until(at(study,100,step,played[i])+1);
        put(BOARD_RACK,SOUND,100);
        assert(hits==1 && board_view(0).rack_steps==1u<<step%24u);
        board_take_export(take);
        int stored=48;
        if(played[i]) {
            uint32_t word=cps7_timing_word(take,0);
            assert(take[1]==1 && (word&8191u)==SOUND*32u+step%24u);stored=(int)(word>>13&127u);
        } else assert(!take[1]);
        assert(stored-48-played[i]<=1 && played[i]-(stored-48)<=1);
        /* The performed hit is not doubled in its own pass, then loops. */
        unsigned before=hits;
        until(at(study,100,(step==24?24:23),24));assert(hits==before);
        until(at(study,100,step+24+1,0));assert(hits==before+1);
        int late=(int)trace[before].frame-(int)at(study,100,step+24,played[i]);
        int one=(int)at(study,100,1,0)/96+1;
        assert(late<=one && late>=-one);
    }
}

static void editing(unsigned study)
{
    groove(study,100);
    assert(refused(BOARD_SEQ_STEP,SOUND,24)==CP_RANGE && !board_view(0).rack_steps);
    assert(refused(BOARD_HIT_OFFSET,3,60)==CP_RANGE);          /* no hit there yet */
    put(BOARD_SEQ_STEP,SOUND,23);
    assert(refused(BOARD_HIT_OFFSET,23,60)==CP_OK && refused(BOARD_HIT_FLAM,24,1)==CP_RANGE);
    assert(refused(BOARD_RHYTHM_CUE,0,0)==CP_NO_ROLE);         /* a 4/4 bank grid */
    assert(board_view(0).rack_steps==1u<<23);

    groove(study,100);
    Panel p={.page=PANEL_RACK,.rack_sound=SOUND};int32_t enc[7]={0};
    #define INPUT(buttons,keys) (panel_input(&p,buttons,keys,enc),fm1_alnk0_irq(),memset(enc,0,sizeof enc))
    INPUT(1u<<11,0);assert(p.rack_edit==1 && !p.bar);
    assert(panel_keys(&p,board_view(0)).pads==0xfffu);
    for(unsigned i=0;i<16;++i) { INPUT(0,1u<<i);INPUT(0,0); }  /* keys 13-16 rest */
    assert(board_view(0).rack_steps==0xfffu);
    INPUT(1u<<1,0);assert(p.bar==12);
    INPUT(0,1u<<11);INPUT(0,0);assert(board_view(0).rack_steps==0x800fffu);
    assert(panel_keys(&p,board_view(0)).enabled==1u<<11);
    unsigned rhythm=board_view(0).rhythm;
    enc[6]=1;INPUT(0,0);assert(p.rack_edit==1 && p.rack_sound==SOUND && p.bar==12);
    assert(board_view(0).rhythm==rhythm && board_view(0).rack_steps==0x800fffu);
    INPUT(1u<<0,0);assert(!p.bar);
    INPUT(1u<<11,0);assert(p.rack_edit==2 && !p.timing_step);
    INPUT(0,1u<<4);INPUT(0,1u<<13);assert(p.timing_step==4);
    INPUT(1u<<1,0);assert(p.timing_step==16 && p.bar==12);
    INPUT(1u<<0,0);assert(p.timing_step==4 && !p.bar);
    enc[3]=99;INPUT(0,0);assert(p.timing_step==23 && p.bar==12);
    enc[4]=-200;INPUT(0,0);assert(board_timing_view(SOUND,23).offset==0);
    INPUT(1u<<11,0);assert(!p.rack_edit);
    #undef INPUT
    /* The lit key follows the grid, one eighth at a time in 12/8. */
    p=(Panel){.page=PANEL_RACK,.rack_edit=1,.rack_sound=SOUND,.bar=12};
    start();until(at(study,100,14,0)+at(study,100,1,0)*3/4);
    fm1_alnk0_irq();assert(panel_keys(&p,board_view(0)).active==1u<<2);
    char face[FACE_LINES][FACE_COLS+1];panel_face(&p,board_view(0),face);
    assert(!memcmp(face[4],"-----------#    ",16));
}

static void fix_crc(uint8_t *slot)
{
    uint32_t crc=~0u;
    for(unsigned i=0;i<136;++i) { crc^=slot[i];for(unsigned b=0;b<8;++b) crc=crc>>1^(0xedb88320u&(0u-(crc&1u))); }
    crc=~crc;for(unsigned i=0;i<4;++i) slot[136+i]=(uint8_t)(crc>>(8*i));
}
static void saving(unsigned study)
{
    memset(flash,255,sizeof flash);boot();
    put(BOARD_CUE,1,0);put(CP_BPM,101,0);put(BOARD_SAVE,1,0);assert(store_commit()==BOARD_SAVED);
    /* Saved with and without 727 hits; each must survive the next power-on. */
    for(unsigned with=0;with<2;++with) {
        put(BOARD_GROOVE_CUE,study,0);put(CP_BPM,117,0);
        if(with) {
            put(BOARD_SEQ_SELECT,SOUND,0);put(BOARD_SEQ_STEP,SOUND,0);put(BOARD_SEQ_STEP,SOUND,23);
            put(BOARD_HIT_OFFSET,23,90);put(BOARD_HIT_FLAM,0,1);put(BOARD_TIGHTEN,30,0);
        }
        put(BOARD_SAVE,5,0);assert(store_commit()==BOARD_SAVED);
        export_state(new_set,new_rhythms);assert(new_rhythms[5*BOARD_RHYTHM_SLOT_BYTES+4]==24);
        boot();verify_state(new_set,new_rhythms);
        put(BOARD_CUE,5,0);
        assert(cp_status(CP_STUDY_ID)==study && cp_status(CP_TEMPO)==117);
        put(BOARD_SEQ_SELECT,SOUND,0);
        assert(board_view(0).rack_steps==(with?0x800001u:0u));
        if(with) {
            BoardTimingView t=board_timing_view(SOUND,23);
            assert(t.offset==90 && t.tighten==30 && t.count==2 && board_timing_view(SOUND,0).flam);
        }
        put(BOARD_CUE,1,0);assert(cp_status(CP_TEMPO)==101);
        put(BOARD_SAVE,1,0);assert(store_commit()==BOARD_SAVED);
    }

    /* A 1.4 record holds the engine's own step count and an empty grid. */
    put(BOARD_GROOVE_CUE,study,0);put(BOARD_SAVE,5,0);
    export_state(old_set,old_rhythms);
    uint8_t *slot=old_rhythms+5*BOARD_RHYTHM_SLOT_BYTES;
    memcpy(new_rhythms,old_rhythms,sizeof old_rhythms);
    slot[4]=(uint8_t)(24*unit(study));fix_crc(slot);
    assert(board_rhythm_slots_load(old_rhythms,sizeof old_rhythms)==CP_OK);
    verify_state(old_set,new_rhythms);                         /* now the 24-step form */
    /* Impossible grids are still refused. */
    static const struct {uint8_t steps,hit;} bad[]={{16,0},{32,0},{24,24},{48,1},{12,0}};
    for(unsigned i=0;i<sizeof bad/sizeof *bad;++i) {
        memcpy(old_rhythms,new_rhythms,sizeof old_rhythms);slot[4]=bad[i].steps;
        if(bad[i].hit) slot[16+bad[i].hit/8]|=(uint8_t)(1u<<bad[i].hit%8);
        fix_crc(slot);
        assert(board_rhythm_slots_load(old_rhythms,sizeof old_rhythms)==CP_BAD_PROJECT);
        verify_state(old_set,new_rhythms);
    }
    /* The single-rhythm file. */
    uint8_t file[BOARD_RHYTHM_BYTES],again[BOARD_RHYTHM_BYTES];
    put(BOARD_SEQ_STEP,SOUND,11);assert(board_rhythm_export(file,sizeof file)==CP_OK && file[4]==24);
    put(BOARD_GROOVE_CUE,0,0);assert(board_rhythm_import(file,sizeof file)==CP_RANGE);
    put(BOARD_GROOVE_CUE,study,0);assert(board_rhythm_import(file,sizeof file)==CP_OK);
    assert(board_rhythm_export(again,sizeof again)==CP_OK && !memcmp(file,again,sizeof file));
}

int main(void)
{
    for(unsigned study=CHILENA;study<=BEMBE;++study) {
        playback(study);recording(study);editing(study);saving(study);
    }
    puts("Compound 727: 6/8 and 12/8 steps, offsets, flams, recording, panel, save/reboot and 1.4 records pass.");
    return 0;
}
