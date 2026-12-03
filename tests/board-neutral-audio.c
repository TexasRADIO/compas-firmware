#define main legacy_store_test_main
#include "board-store.c"
#undef main
int main(void)
{
    for(unsigned study=0;study<BOARD_GROOVE_PRESETS;++study) {
        board_init();put(BOARD_GROOVE_CUE,study,0);put(BOARD_MASTER,100,0);
        unsigned steps=cp_status(CP_STEP_COUNT);
        if(steps==16 || steps==32) {
            put(BOARD_SEQ_SELECT,14,0);put(BOARD_SEQ_STEP,14,3);
#if defined(COMPAS_CPS7) && defined(COMPAS_NEUTRAL_TIGHTEN)
            put(BOARD_HIT_OFFSET,3,72);put(BOARD_TIGHTEN,100,0);
#endif
        }
        put(CP_START,0,0);
        uint64_t hash=14695981039346656037ull;
        for(unsigned block=0;block<2400;++block) {
            fm1_alnk0_irq();
            for(unsigned i=0;i<BOARD_WORDS;++i) {
                uint32_t word=(uint32_t)board_dma[0][i];
                for(unsigned b=0;b<4;++b) {hash^=(word>>(8*b))&255u;hash*=1099511628211ull;}
            }
        }
        printf("%u %016llx\n",study,(unsigned long long)hash);
    }
    return 0;
}
