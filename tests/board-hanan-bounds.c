/* Exercise the actual Hanan mixer with an out-of-rack compound position. */
#include <assert.h>
#include <stdint.h>
#include "board.h"
static unsigned position,rack_sequence=1;
static uint32_t rack_pattern_accents[15],rack_pattern[15],record_pending[15];
uint32_t cp_status(uint32_t key) {assert(key==CP_POSITION);return position;}
#include "../board/hanan.inc"
int main(void)
{
    uint8_t controls[4]={100,100,12,0};
    assert(board_kumbia_restore(controls));board_kumbia_level_set(100);
    board_hanan_mode=HANAN_LAYER;
    rack_pattern_accents[0]=rack_pattern[0]=UINT32_MAX;
    for(position=0;position<48;++position) {
        board_hanan_step((position&15u)*2u,0);
        assert(kumbia_accent==(position<32));
        for(unsigned i=0;i<128;++i) {
            int32_t v=hanan_mix();assert(v>=-32768 && v<=32767);
        }
    }
    hanan_hit(0,157);controls[0]=0;
    assert(board_kumbia_restore(controls) && kumbia_drive_live==100);
    unsigned before=kumbia_drive_live;
    for(unsigned i=0;i<1100;++i) {
        hanan_mix();assert(kumbia_drive_live<=before && before-kumbia_drive_live<=1);
        before=kumbia_drive_live;
    }
    assert(!kumbia_drive_live);
    controls[0]=100;assert(board_kumbia_restore(controls));
    for(unsigned i=0;i<1100;++i) {
        hanan_mix();assert(kumbia_drive_live>=before && kumbia_drive_live-before<=1);
        before=kumbia_drive_live;
    }
    assert(kumbia_drive_live==100);
    hanan_clear();
    return 0;
}
