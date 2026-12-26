/* A show holding a 6/8 or 12/8 song must survive the next power-on. */
#define main legacy_store_test_main
#include "board-store.c"
#undef main

static void fix_crc(uint8_t *slot)
{
    uint32_t crc=~0u;
    for(unsigned i=0;i<136;++i) { crc^=slot[i];for(unsigned b=0;b<8;++b) crc=crc>>1^(0xedb88320u&(0u-(crc&1u))); }
    crc=~crc;for(unsigned i=0;i<4;++i) slot[136+i]=(uint8_t)(crc>>(8*i));
}
int main(void)
{
    for(unsigned study=36;study<=37;++study) {
        const unsigned steps=study==36?24:48;
        memset(flash,255,sizeof flash);boot();
        put(BOARD_CUE,1,0);put(CP_BPM,101,0);put(BOARD_SAVE,1,0);assert(store_commit()==BOARD_SAVED);
        put(BOARD_GROOVE_CUE,study,0);put(CP_BPM,117,0);put(BOARD_SAVE,5,0);
        assert(cp_status(CP_STEP_COUNT)==steps && store_commit()==BOARD_SAVED);
        export_state(new_set,new_rhythms);
        boot();verify_state(new_set,new_rhythms);
        put(BOARD_CUE,5,0);assert(cp_status(CP_STUDY_ID)==study && cp_status(CP_TEMPO)==117);
        /* and later saves still reach the journal */
        put(BOARD_CUE,1,0);assert(cp_status(CP_TEMPO)==101);
        put(CP_BPM,103,0);put(BOARD_SAVE,1,0);assert(store_commit()==BOARD_SAVED);
        boot();put(BOARD_CUE,1,0);assert(cp_status(CP_TEMPO)==103);
        put(BOARD_CUE,5,0);assert(cp_status(CP_STUDY_ID)==study);

        /* Impossible records are still refused and change nothing. */
        export_state(new_set,new_rhythms);
        uint8_t *slot=old_rhythms+5*BOARD_RHYTHM_SLOT_BYTES;
        for(unsigned bad=0;bad<3;++bad) {
            memcpy(old_rhythms,new_rhythms,sizeof old_rhythms);
            if(bad==0) slot[16]|=1;                            /* a hit in an empty grid */
            else slot[4]=(uint8_t)(bad==1?32:72-steps);        /* another meter's count */
            fix_crc(slot);
            assert(board_rhythm_slots_load(old_rhythms,sizeof old_rhythms)==CP_BAD_PROJECT);
            verify_state(new_set,new_rhythms);
        }
    }
    puts("Compound save: 6/8 and 12/8 songs survive power-on and later saves pass.");
    return 0;
}
