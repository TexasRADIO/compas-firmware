/* Undo of the last save: the show before it comes back, stays after a power
 * cut at any byte, and can itself be undone. Real store and board code. */
#define main legacy_store_test_main
#include "board-store.c"
#undef main

static unsigned tempo(unsigned slot) { put(BOARD_CUE,slot,0);return cp_status(CP_TEMPO); }
static void save(unsigned bpm)
{
    put(BOARD_CUE,1,0);put(CP_BPM,bpm,0);put(BOARD_SAVE,1,0);
    assert(store_commit()==BOARD_SAVED);
}
int main(void)
{
    memset(flash,255,sizeof flash);boot();
    const unsigned factory=tempo(1);
    operations=0;assert(store_undo()==CP_RANGE && !operations);   /* nothing saved yet */

    /* The first save goes back to the factory show, and forward again. */
    save(101);
    assert(store_undo()==BOARD_UNDONE && tempo(1)==factory);
    boot();assert(tempo(1)==factory);
    assert(store_undo()==BOARD_SAVED && tempo(1)==101);
    boot();assert(tempo(1)==101);
    assert(store_undo()==BOARD_UNDONE);save(102);                 /* save after undoing the first */
    boot();assert(tempo(1)==102);
    assert(store_undo()==BOARD_UNDONE && tempo(1)==factory);
    assert(store_undo()==BOARD_SAVED && tempo(1)==102);

    /* Every later save, from either sector, before and after power-on. */
    for(unsigned bpm=103;bpm<109;++bpm) {
        const unsigned before=bpm-1;
        if(bpm&1) boot();
        save(bpm);
        if(bpm%3==0) boot();
        assert(store_undo()==BOARD_UNDONE && tempo(1)==before);
        boot();assert(tempo(1)==before);
        assert(store_undo()==BOARD_SAVED && tempo(1)==bpm);
        boot();assert(tempo(1)==bpm);
    }
    /* A new save after an undo replaces the undone one, not the open show. */
    assert(store_undo()==BOARD_UNDONE && tempo(1)==107);
    save(120);boot();assert(tempo(1)==120);
    assert(store_undo()==BOARD_UNDONE && tempo(1)==107);
    assert(store_undo()==BOARD_SAVED && tempo(1)==120);

    /* A cut or a refused program leaves one of the two shows, never neither. */
    memcpy(latest,flash,sizeof flash);
    for(unsigned cut=0;cut<=4;++cut) {
        memcpy(flash,latest,sizeof flash);budget=UINT_MAX;boot();
        budget=cut;written=0;const unsigned done=store_undo();budget=UINT_MAX;
        assert(done==(cut?BOARD_UNDONE:CP_RANGE));
        assert(tempo(1)==(cut?107:120));
        boot();assert(tempo(1)==(cut?107:120));
        save(130);boot();assert(tempo(1)==130);
    }
    /* A save cut short after an undo keeps the show that was open. */
    memcpy(flash,latest,sizeof flash);boot();
    assert(store_undo()==BOARD_UNDONE);memcpy(previous,flash,sizeof flash);
    for(unsigned cut=0;cut<STORE_SECTOR+CPS7_BYTES+12;cut+=61) {
        memcpy(flash,previous,sizeof flash);budget=UINT_MAX;boot();
        put(BOARD_CUE,1,0);put(CP_BPM,140,0);put(BOARD_SAVE,1,0);
        budget=cut;written=0;assert(store_commit()==BOARD_SESSION);
        budget=UINT_MAX;boot();assert(tempo(1)==107);
    }
    /* A damaged or unreadable other copy: refused, and nothing changes. */
    memcpy(flash,latest,sizeof flash);boot();
    for(unsigned sector=0;sector<2;++sector) {
        memcpy(flash,latest,sizeof flash);boot();
        flash[sector*STORE_SECTOR+STORE_PAGE+20]^=1;
        memcpy(previous,flash,sizeof flash);
        const unsigned done=store_undo();
        if(done==CP_RANGE) assert(!memcmp(previous,flash,sizeof flash) && tempo(1)==120);
        else assert(done==BOARD_UNDONE && tempo(1)==107);
    }
    /* The marks run out after 32 swaps; the next save starts them again. */
    memcpy(flash,latest,sizeof flash);boot();
    unsigned swaps=0;
    while(store_undo()!=CP_RANGE) ++swaps;
    assert(swaps>=28 && swaps<=32);
    const unsigned open=tempo(1);
    boot();assert(tempo(1)==open);
    save(150);assert(store_undo()==BOARD_UNDONE && tempo(1)==open);

    /* One failed read at power-on no longer closes the show or its saves. */
    for(unsigned bad=1;bad<=2;++bad) {
        memcpy(flash,latest,sizeof flash);fail_read=bad;boot();assert(tempo(1)==120);
        save(151);boot();assert(tempo(1)==151);
    }
    /* Volume and the open song stay as they were. */
    memcpy(flash,latest,sizeof flash);boot();
    put(BOARD_MASTER,63,0);put(BOARD_CUE,1,0);
    const BoardView view=board_view(0);
    assert(store_undo()==BOARD_UNDONE);
    board_store_reopen(view.song,view.master);board_store_result(BOARD_UNDONE);
    fm1_alnk0_irq();
    assert(board_view(0).master==63 && board_view(0).song==1 && board_view(0).bpm==107);
    assert(board_view(0).result==BOARD_UNDONE);

    /* The gesture: a full second of GLO alone, begun on the show page. */
    UndoHold hold={0,0};
    const uint32_t second=UNDO_HOLD_TICKS,start=UINT32_MAX-1000;    /* over a timer wrap */
    assert(!undo_hold(&hold,0,1,1,start) && !undo_hold(&hold,1,0,1,start+2*second)); /* opened the page */
    assert(!undo_hold(&hold,1,1,1,start) && !undo_hold(&hold,1,0,1,start+second-1));
    assert(undo_hold(&hold,1,0,1,start+second) && !undo_hold(&hold,1,0,1,start+3*second)); /* once */
    assert(!undo_hold(&hold,1,1,1,start) && !undo_hold(&hold,1,0,0,start+5));       /* another control */
    assert(!undo_hold(&hold,1,0,1,start+second));
    puts("Store undo: factory, every sector order, redo, power cuts, bad copies, mark limit, read retry and gesture pass.");
    return 0;
}
