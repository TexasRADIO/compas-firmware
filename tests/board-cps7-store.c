/* Reuse byte-interruptible NOR and the real board owners from the legacy
 * journal test. The legacy main remains compiled but is not run here. */
#define main legacy_store_test_main
#include "board-store.c"
#undef main

int main(void)
{
    uint8_t timing[CPS7_TIMING_BYTES],restored[CPS7_TIMING_BYTES];
    memset(flash,255,sizeof flash);boot();
    put(BOARD_CUE,1,0);put(BOARD_RHYTHM_CUE,1,0);put(BOARD_SAVE,1,0);
    export_state(old_set,old_rhythms);
    /* Seed a real previous-generation CPS4. It must remain byte-exact through
     * an interrupted migration, and all of its music must survive migration. */
    memcpy(flash+STORE_PAGE,old_set,sizeof old_set);
    memcpy(flash+STORE_PAGE+sizeof old_set,old_rhythms,sizeof old_rhythms);
#ifdef COMPAS_HANAN
    const uint8_t kit[5]={17,63,8,24,75};
    memcpy(flash+STORE_PAGE+STORE_SHOW_BYTES,kit,sizeof kit);
    header(0,"CPS6",1,CPS7_OLD_BYTES);
#else
    header(0,"CPS4",1,STORE_SHOW_BYTES);
#endif
    memcpy(previous,flash,sizeof flash);
    boot();verify_state(old_set,old_rhythms);
    assert(board_expression_export(timing)==CP_OK && cps7_timing_valid(timing) && !timing[1]);
    timing[3]=37;assert(board_expression_load(timing)==CP_OK);
    prepare_change();export_state(new_set,new_rhythms);
    unsigned added=0;
    for(unsigned slot=0;slot<16 && added<8;++slot)for(unsigned lane=0;lane<15 && added<8;++lane) {
        const uint8_t *r=new_rhythms+slot*151;
        if(!r[0])continue;
        uint32_t hits=cps7_word(r+16+lane*8);
        for(unsigned step=0;step<32 && added<8;++step)if(hits&(1u<<step)) {
            assert(cps7_timing_put(timing,(slot*15+lane)*32+step,(int)added-4,1)==1);
            ++added;
        }
    }
    assert(added==8 && board_expression_load(timing)==CP_OK);
    written=operations=0;assert(store_commit()==BOARD_SAVED);
    assert(written==STORE_SECTOR+CPS7_BYTES+12 && !memcmp(flash+STORE_SECTOR,"CPS7",4));
    assert(!memcmp(flash,previous,STORE_SECTOR));memcpy(latest,flash,sizeof flash);
    boot();verify_state(new_set,new_rhythms);
    assert(board_expression_export(restored)==CP_OK && !memcmp(timing,restored,sizeof timing));
#ifdef COMPAS_HANAN
    uint8_t controls[4];board_kumbia_export(controls);
    assert(!memcmp(controls,kit,4) && board_kumbia_level()==75);
#endif

    const unsigned cuts=STORE_SECTOR+CPS7_BYTES+12;
    for(unsigned direction=0;direction<2;++direction)for(unsigned cut=0;cut<cuts;++cut) {
        const uint8_t *baseline=direction?latest:previous;
        unsigned kept=direction?STORE_SECTOR:0;
        memcpy(flash,baseline,sizeof flash);budget=UINT_MAX;boot();prepare_change();
        budget=cut;written=0;assert(store_commit()==BOARD_SESSION);
        assert(!memcmp(flash+kept,baseline+kept,STORE_SECTOR));
        budget=UINT_MAX;boot();verify_state(direction?new_set:old_set,direction?new_rhythms:old_rhythms);
        assert(board_expression_export(restored)==CP_OK);
        assert(restored[3]==(direction?37:0));
        if(direction)assert(!memcmp(timing,restored,sizeof timing));
        else assert(!restored[1]);
#ifdef COMPAS_HANAN
        assert(board_kumbia_level()==75);
#endif
    }
    /* Valid outer CRC cannot bless a malformed ternary byte or timing header. */
    memcpy(flash,latest,sizeof flash);
    flash[STORE_SECTOR+STORE_PAGE+CPS7_SET_BYTES+16]=243;
    header(STORE_SECTOR,"CPS7",2,CPS7_BYTES);boot();verify_state(old_set,old_rhythms);
    prepare_change();memcpy(previous,flash,sizeof flash);operations=0;
    assert(store_commit()==BOARD_SESSION && !operations && !memcmp(previous,flash,sizeof flash));
    /* A future format or read failure must never be overwritten by SAVE. */
    memcpy(flash,latest,sizeof flash);memcpy(flash+STORE_SECTOR,"CPS8",4);
    boot();verify_state(old_set,old_rhythms);prepare_change();
    memcpy(previous,flash,sizeof flash);operations=0;
    assert(store_commit()==BOARD_SESSION && !operations);
    assert(!memcmp(previous,flash,sizeof flash) && !board_store_pending());
    memcpy(flash,latest,sizeof flash);flash[STORE_SECTOR+STORE_PAGE+10]^=1;
    boot();prepare_change();memcpy(previous,flash,sizeof flash);operations=0;
    assert(store_commit()==BOARD_SESSION && !operations && !memcmp(previous,flash,sizeof flash));
    memcpy(flash,latest,sizeof flash);fail_read=3;boot();prepare_change(); /* a fault that lasts */
    memcpy(previous,flash,sizeof flash);operations=0;
    assert(store_commit()==BOARD_SESSION && !operations && !memcmp(previous,flash,sizeof flash));
    memcpy(flash,latest,sizeof flash);
    flash[STORE_SECTOR+STORE_PAGE+CPS7_BASE_BYTES+1]=129;
    header(STORE_SECTOR,"CPS7",2,CPS7_BYTES);boot();verify_state(old_set,old_rhythms);
    prepare_change();memcpy(previous,flash,sizeof flash);operations=0;
    assert(store_commit()==BOARD_SESSION && !operations && !memcmp(previous,flash,sizeof flash));
    printf("CPS7 journal: %u byte cuts; legacy migration, CPS7 replacement, timing recall, malformed fallback pass.\n",cuts*2);
    return 0;
}
