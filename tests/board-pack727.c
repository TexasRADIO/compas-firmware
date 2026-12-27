/* The 727 decoder against the PCM it was packed from, run by
 * tests/test_board_pack727.py on a bank of awkward clips. */
#include "../board/board.c"
#include <assert.h>
#include <stdio.h>

/* The hardware hooks board.c calls; none runs here. */
uint32_t board_lock(void) { return 0; }
void board_unlock(uint32_t state) { (void)state; }
uint32_t board_ticks(void) { return 0; }
uint32_t board_pending(void) { return 0; }
void board_ack_aux(uint32_t pending) { (void)pending; }
unsigned board_free_half(void) { return 0; }
void board_ack_half(void) {}
void board_disable_output(void) {}

static int16_t pcm[1<<20];
int main(int argc,char **argv)
{
    assert(argc==2);
    FILE *in=fopen(argv[1],"rb");assert(in);
    size_t count=fread(pcm,2,sizeof pcm/2,in),at=0;
    fclose(in);
    for(unsigned sound=0;sound<RACK_SOUNDS;++sound) {
        /* Two voices of one clip, a few samples apart, share no state. */
        Player first,late;
        begin(&first,sound,128);begin(&late,sound,128);
        for(uint32_t i=0;i<clips[sound].frames;++i) {
            assert(at+i<count);
            assert(next727(&first,7)==pcm[at+i]);
            if(i>=7) assert(next727(&late,7)==pcm[at+i-7]);
        }
        assert(!first.remaining && late.remaining==(clips[sound].frames<7?clips[sound].frames:7));
        at+=clips[sound].frames;
    }
    assert(at==count);
    /* The gain shift is C's division, negative samples included. */
    Player player={.remaining=1u<<20};
    for(int32_t v=-16384;v<=16383;++v) for(unsigned gain=1;gain<256;gain+=v%64?85:1) {
        player.at=0;player.gain=(uint8_t)gain;player.group[0]=(int16_t)v;player.remaining=2;
        assert(next727(&player,7)==v*(int32_t)gain/128);
        player.at=0;
        assert(next727(&player,9)==v*(int32_t)gain/512);
    }
    puts("PASS 727 decoder: every sample and gain");
}
