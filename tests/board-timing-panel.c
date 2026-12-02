#define main legacy_store_test_main
#include "board-store.c"
#undef main
#include "panel.h"
#include <stddef.h>

_Static_assert(sizeof(Panel)==20,"preserve browser Panel ABI");
_Static_assert(offsetof(Panel,timing_step)==19,"use old padding only");
static Panel p;
static void input(unsigned button,unsigned keys,unsigned knob,int delta)
{
    int32_t enc[7]={0};if(knob<7)enc[knob]=delta;
    panel_input(&p,button,keys,enc);fm1_alnk0_irq();
}
int main(void)
{
    board_init();put(BOARD_GROOVE_CUE,0,0);
    put(BOARD_SEQ_SELECT,14,0);put(BOARD_SEQ_STEP,14,1);
    p=(Panel){.page=PANEL_RACK,.rack_sound=14};
    input(1u<<11,0,7,0);assert(p.rack_edit==1);
    input(1u<<11,0,7,0);assert(p.rack_edit==2);
    unsigned hits=board_view(0).rack_steps;
    input(0,1u<<1,7,0);assert(p.timing_step==1);
    assert(board_view(0).rack_steps==hits); /* selecting does not erase */
    input(0,0,4,-24);input(0,0,5,37);input(1u<<3,0,7,0);
    BoardTimingView t=board_timing_view(14,1);
    assert(t.offset==24 && t.flam && t.tighten==37 && t.count==1);
    input(0,0,4,-200);assert(board_timing_view(14,1).offset==0);
    input(0,0,4,200);assert(board_timing_view(14,1).offset==96);
    input(0,0,5,200);assert(board_timing_view(14,1).tighten==100);
    input(0,0,5,-200);assert(board_timing_view(14,1).tighten==0);
    input(1u<<1,0,7,0);assert(p.timing_step==17 && p.bar==16);
    input(1u<<0,0,7,0);assert(p.timing_step==1 && p.bar==0);
    input(0,0,3,200);assert(p.timing_step==31 && p.bar==16);
    input(0,0,3,-200);assert(p.timing_step==0 && p.bar==0);
    input(0,0,2,-1);assert(p.rack_sound==13 && board_view(0).rack_sequence_sound==13);
    input(1u<<11,0,7,0);assert(!p.rack_edit);
    puts("Timing panel: ABI, SEQ cycle, key selection, four knobs, flam, clamps and bar navigation pass.");
    return 0;
}
