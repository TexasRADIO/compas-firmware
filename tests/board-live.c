/* Exercise the board mailbox and real audio callbacks, with simulated NOR. */
#define main store_test_entry
#include "board-store.c"
#undef main
#include "live-drum.h"
static uint8_t state[43],file[1028];
static void fresh(unsigned i)
{
    memset(flash,255,sizeof flash);boot();put(BOARD_GROOVE_CUE,i,0);
    put(CP_BPM,180,0);put(BOARD_PART,PART_VERSE_A,0);
    assert(cp_status(CP_STUDY_ID)==i);
}
static unsigned live_value(unsigned n){board_live_status(state);return state[n];}
static void phrase(void)
{
    unsigned prev=cp_status(CP_POSITION);
    for(unsigned i=0;i<6000;i++){
        fm1_alnk0_irq();
        unsigned pos=cp_status(CP_POSITION);
        if(pos<prev || !cp_status(CP_PLAYING))return;
        prev=pos;
    }
    assert(!"phrase never landed");
}
static void conductor(void)
{
    for(unsigned id=0;id<BOARD_GROOVE_PRESETS;id++){
        fresh(id);put(BOARD_LIVE,8,1);put(CP_START,0,0);
        put(BOARD_PART,PART_CHORUS,0);put(CP_SECTION,1,0);
        assert(board_view(0).next_part==PART_CHORUS);phrase();
        assert(board_view(0).part==PART_CHORUS && cp_status(CP_ACTIVE)==1);
        put(CP_SECTION,2,0);put(BOARD_PART,PART_VERSE_B,0);phrase();
        assert(board_view(0).part==PART_VERSE_B && cp_status(CP_ACTIVE)==2);
        put(BOARD_CUE,1,0);put(CP_SECTION,0,0);assert(board_view(0).next_song==1);
        put(BOARD_PART,PART_END,0);put(CP_SECTION,1,0);phrase();
        assert(board_view(0).part==PART_END);phrase();
        assert(!cp_status(CP_PLAYING));
    }
    printf("Independent cue, Energy, set cue and ending on %u grooves OK\n",BOARD_GROOVE_PRESETS);
}
static void rehearsal(unsigned study)
{
    fresh(study);put(BOARD_DRUM,0,2);put(BOARD_LIVE,1,1);
    assert(cp_status(CP_PLAYING));put(CP_FILL,0,0);put(BOARD_PART,PART_VERSE_B,0);
    put(BOARD_PART,PART_CHORUS,0);phrase();put(BOARD_PART,PART_END,0);
    phrase();phrase();
    assert(!cp_status(CP_PLAYING)&&cp_status(CP_STUDY_ID)==study);
    unsigned size=board_form_read(file);
    assert(file[2]==6 && size==52 && file[4]==PART_VERSE_A && file[20]==PART_CHORUS && file[36]==PART_END);
    assert(file[12]&16);
    assert(board_form_load(file,size-1)==CP_BAD_PROJECT);
    file[7]=16;assert(board_form_load(file,size)==CP_BAD_PROJECT);
    file[7]=2;assert(board_form_load(file,size)==CP_OK);
    put(BOARD_DRUM,0,0);put(BOARD_LIVE,2,1);
    assert(live_value(12)==2 && live_value(0)==2);
    put(BOARD_LIVE,3,0);phrase();assert(board_view(0).part==PART_VERSE_A);
    put(BOARD_LIVE,4,0);phrase();assert(board_view(0).part==PART_CHORUS);
    put(BOARD_LIVE,5,1);assert(live_value(6));
    assert(board_saludo_velocity(10,1,96)==96 && board_saludo_velocity(10,3,96)==54);
    put(CP_STOP,0,0);assert(!live_value(6)&&!live_value(0));
    put(BOARD_LIVE,2,1);phrase();phrase();phrase();
    assert(!cp_status(CP_PLAYING));
    printf("Study %u rehearsal, replay, HOLD, NEXT, stop, form validation OK\n",study);
}
static void capture(unsigned study)
{
    fresh(study);put(BOARD_LIVE,6,3);put(CP_START,0,0);
    assert(live_value(8)==2);
    put(BOARD_RACK,3,98);put(BOARD_RACK,3,96);
    assert(live_value(10)==1 && !live_value(9) && !board_view(0).rack_steps);
    put(BOARD_LIVE,6,3);phrase();put(BOARD_RACK,3,110);phrase();
    assert(live_value(9)&&board_view(0).rack_steps);
    put(BOARD_LIVE,7,0);assert(!live_value(9)&&!board_view(0).rack_steps);
    put(CP_STOP,0,0);
}
static void drums(void)
{
    assert(drum_family(8)==8 && !drum_family(9));fresh(0);put(BOARD_DRUM,0,15);
    for(unsigned i=0;i<15;i++){put(BOARD_RACK,i,120);assert(live_value(24+i)==1);}
    drum_defaults();
    for(unsigned i=0;i<9;i++){
        LiveDrum a,b;
        drum_strike(&a,i,35);drum_strike(&b,i,120);
        unsigned diff=0;
        for(unsigned f=0;f<4096;f++)diff+=drum_knot(&a)!=drum_knot(&b);
        assert(diff>100);
        for(unsigned bits=0;bits<16;bits++){
            for(unsigned k=1;k<5;k++)drum_knobs[k]=(bits>>(k-1)&1)*100;
            drum_strike(&a,i,255);
            for(unsigned f=0;f<44100 && a.env;f++)(void)drum_knot(&a);
        }
        drum_defaults();
    }
    puts("9 modal voices, velocity response, all 16 parameter corners, 15 strike counters OK");
}
int main(void)
{
    drums();conductor();
    const unsigned ids[]={10,36,37};
    for(unsigned i=0;i<3;i++){rehearsal(ids[i]);capture(ids[i]);}
    puts("One-pass capture, collision rollback and undo OK");return 0;
}
