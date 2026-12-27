/* Produce an ordinary CPS7 virtual journal using the actual store code.
 * This file never opens a device; argv[1] is a new emulator input file, and
 * argv[2] an optional groove number (36 is 6/8, 37 is 12/8). */
#include <stdlib.h>
#define main legacy_store_test_main
#include "board-store.c"
#undef main
int main(int argc,char **argv)
{
    assert(argc==2 || argc==3);memset(flash,255,sizeof flash);boot();
    put(BOARD_GROOVE_CUE,argc==3?(unsigned)atoi(argv[2]):0u,0);put(CP_BPM,180,0);put(CP_FEEL,100,0);
    for(unsigned i=0;i<4;++i)put(BOARD_OVERLAY,i,1);
    unsigned count=0;
    for(unsigned step=0;step<9;++step)for(unsigned lane=0;lane<15 && count<128;++lane) {
        put(BOARD_SEQ_SELECT,lane,0);put(BOARD_SEQ_STEP,lane,step);
        put(BOARD_HIT_OFFSET,step,(step&1)?72:24);put(BOARD_HIT_FLAM,step,1);++count;
    }
    put(BOARD_SEQ_SELECT,14,0);put(BOARD_SEQ_ENABLE,1,0);
    put(BOARD_HANAN_MOD,0,100);put(BOARD_HANAN_MOD,1,100);
    put(BOARD_HANAN_MOD,2,24);put(BOARD_HANAN_MOD,3,54);put(BOARD_HANAN_LEVEL,0,100);
    put(BOARD_SAVE,0,0);assert(board_view(0).result==BOARD_SESSION);
    assert(store_commit()==BOARD_SAVED);
    boot();put(BOARD_CUE,0,0);
    uint8_t take[CPS7_TIMING_BYTES];assert(!board_take_export(take));assert(take[1]==128);
    assert(board_view(0).bpm==180 && board_view(0).rack_sequence==1);
    FILE *out=fopen(argv[1],"wb");assert(out);
    for(unsigned i=0;i<1u<<20;++i) {
        unsigned c=i>=STORE_A && i<STORE_B+STORE_SECTOR?flash[i-STORE_A]:255;
        assert(fputc(c,out)!=EOF);
    }
    assert(!fclose(out));
    puts("Virtual CPS7 fixture: 128 flammed offsets, alternating early/late steps, all 15 lanes, 180 BPM, full feel, four overlays, maximum saved Kumbia settings.");
    return 0;
}
