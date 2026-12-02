#define main legacy_store_test_main
#include "board-store.c"
#undef main

static uint8_t take[CPS7_TIMING_BYTES],pool[CPS7_TIMING_BYTES];
static uint32_t event(unsigned index)
{ assert(board_take_export(take)==CP_OK);return cps7_timing_word(take,index); }
static void rhythm(void)
{
    put(BOARD_GROOVE_CUE,0,0);assert(cp_status(CP_STEP_COUNT)==32);
    put(BOARD_SEQ_SELECT,0,0);put(BOARD_SEQ_STEP,0,0);
}
int main(void)
{
    board_init();rhythm();
    put(BOARD_HIT_OFFSET,0,60);put(BOARD_HIT_FLAM,0,1);put(BOARD_TIGHTEN,37,0);
    assert((event(0)>>13&127u)==60 && (event(0)>>20&1u) && take[1]==1 && take[2]==37);
    put(BOARD_SAVE,2,0);assert(board_view(0).result==BOARD_SESSION);
    assert(board_expression_export(pool)==CP_OK && pool[1]==1 && pool[4]==37);
    put(BOARD_CUE,0,0);board_take_export(take);assert(!take[1] && !take[2]);
    put(BOARD_CUE,2,0);assert((event(0)>>13&127u)==60 && take[2]==37);
    put(BOARD_HIT_OFFSET,0,38);assert((event(0)>>13&127u)==38);
    put(BOARD_CUE,2,0);assert((event(0)>>13&127u)==60); /* discard unsaved edit */
    put(BOARD_SAVE,3,0);assert(board_view(0).result==BOARD_SESSION);
    put(BOARD_CUE,2,0);put(BOARD_SEQ_STEP,0,0);board_take_export(take);assert(!take[1]);
    put(BOARD_SAVE,2,0);put(BOARD_CUE,3,0);assert((event(0)>>13&127u)==60);
    put(BOARD_RHYTHM_CUE,1,0);board_take_export(take);assert(!take[1] && !take[2]);

    /* Capture a real performed offset; neutral step recording would lose it. */
    board_init();rhythm();put(BOARD_REC,1,0);put(CP_START,0,0);
    for(unsigned i=0;i<8;++i)fm1_alnk0_irq();
    put(BOARD_RACK,0,100);board_take_export(take);
    assert(take[1]==1 && ((event(0)>>13)&127u)!=48);
    put(CP_STOP,0,0);put(BOARD_SAVE,4,0);put(BOARD_CUE,0,0);put(BOARD_CUE,4,0);
    assert((event(0)>>13&127u)!=48);

    /* Import cannot reattach saved timing to a hit that no longer exists. */
    board_init();rhythm();put(BOARD_HIT_OFFSET,0,60);put(BOARD_SAVE,0,0);
    assert(board_expression_export(pool)==CP_OK && pool[1]==1);
    put(BOARD_SEQ_STEP,0,0);put(BOARD_SAVE,0,0);
    assert(board_expression_load(pool)==CP_BAD_PROJECT);
    assert(board_expression_export(pool)==CP_OK && pool[1]==0);

    /* Fill the saved pool in one song. A copy cannot overwrite any destination
     * music when the merged show would exceed capacity. Re-saving fits. */
    board_init();put(BOARD_GROOVE_CUE,0,0);
    for(unsigned lane=0;lane<4;++lane) {
        put(BOARD_SEQ_SELECT,lane,0);
        for(unsigned step=0;step<32;++step) {
            put(BOARD_SEQ_STEP,lane,step);put(BOARD_HIT_OFFSET,step,49);
        }
    }
    board_take_export(take);assert(take[1]==128);
    put(BOARD_SAVE,0,0);assert(board_view(0).result==BOARD_SESSION);
    assert(board_store_snapshot(old_set));assert(board_expression_export(pool)==CP_OK);
    put(BOARD_SAVE,1,0);assert(board_view(0).result==BOARD_TIMING_FULL);
    assert(board_store_snapshot(new_set));assert(!memcmp(old_set,new_set,sizeof old_set));
    uint8_t after[sizeof pool];assert(board_expression_export(after)==CP_OK);
    assert(!memcmp(pool,after,sizeof pool));
    put(BOARD_SAVE,0,0);assert(board_view(0).result==BOARD_SESSION);
    puts("Active take: capture, recall, copy, discard, preset replacement, hit deletion, atomic full-show SAVE refusal pass.");
    return 0;
}
