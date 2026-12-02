#define main legacy_store_test_main
#include "board-store.c"
#undef main
static unsigned frames,hits;
static struct {unsigned frame,sound,gain;} trace[128];
void compas_timing_test_frame(void){++frames;}
void compas_timing_test_hit(unsigned sound,unsigned gain)
{ if(hits<128){trace[hits].frame=frames;trace[hits].sound=sound;trace[hits].gain=gain;}++hits; }
static void setup(unsigned bpm,unsigned step,int offset,unsigned flam,unsigned tighten)
{
    board_init();put(BOARD_GROOVE_CUE,0,0);put(CP_BPM,bpm,0);
    put(BOARD_SEQ_ENABLE,2,0);put(BOARD_SEQ_SELECT,14,0);put(BOARD_SEQ_STEP,14,step);
    put(BOARD_HIT_OFFSET,step,(unsigned)(offset+48));put(BOARD_HIT_FLAM,step,flam);
    put(BOARD_TIGHTEN,tighten,0);hits=frames=0;put(CP_START,0,0);
}
static void until(unsigned frame){while(frames<frame)assert(cp_render(1)==CP_OK);}
static unsigned at(unsigned bpm,unsigned step,int offset)
{ return (unsigned)(((uint64_t)(step*96+offset)*44100*60+96*bpm*4-1)/(96*bpm*4)); }
int main(void)
{
    for(unsigned bpm=60;bpm<=180;bpm+=60) {
        setup(bpm,1,24,0,0);until(at(bpm,2,0));
        assert(hits==1 && trace[0].frame==at(bpm,1,24));
        setup(bpm,1,-24,0,0);until(at(bpm,2,0));
        assert(hits==1 && trace[0].frame==at(bpm,1,-24));
        setup(bpm,1,24,0,100);until(at(bpm,2,0));
        assert(hits==1 && trace[0].frame==at(bpm,1,0));
        setup(bpm,1,0,1,0);until(at(bpm,2,0));
        assert(hits==2 && trace[1].frame==at(bpm,1,0));
        assert(trace[1].frame-trace[0].frame>=705 && trace[1].frame-trace[0].frame<=706);
        assert(trace[0].gain<trace[1].gain);
        setup(bpm,0,-24,1,0);until(at(bpm,33,0));
        assert(hits==3 && trace[0].frame==0); /* first-start grace omitted */
        assert(trace[2].frame==at(bpm,32,-24));
    }
    /* Same-frame exclusive voices remain in the historic hardware order. */
    setup(120,1,24,0,100);put(CP_STOP,0,0);
    put(BOARD_SEQ_STEP,0,1);put(BOARD_SEQ_STEP,1,1);
    frames=hits=0;put(CP_START,0,0);until(at(120,2,0));
    assert(hits==3 && trace[0].sound==0 && trace[1].sound==1 && trace[2].sound==14);
    puts("Playback timing: exact early/late/tightened hits, main-on-grid flams, first-start policy, bar wrap and voice ordering pass at 60/120/180 BPM.");
    return 0;
}
