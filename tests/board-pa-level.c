#include "board.h"
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

static unsigned pending, half;
uint32_t board_ticks(void) { return 0; }
uint32_t board_pending(void) { return pending; }
void board_ack_aux(uint32_t value) { (void)value; }
unsigned board_free_half(void) { return half; }
void board_ack_half(void) {}
void board_disable_output(void) {}
uint32_t board_lock(void) { return 0; }
void board_unlock(uint32_t value) { (void)value; }
static void put(unsigned cmd,unsigned a,unsigned b)
{
    assert(board_submit((BoardCommand){cmd,a,b})==CP_OK);
}
static void callback(void)
{
    pending=BOARD_HALF_IRQ;
    fm1_alnk0_irq();
    half^=1u;
    pending=0;
}
int main(void)
{
    puts("groove,energy,peak,peak_dbfs,rms_dbfs,rails");
    for(unsigned groove=0;groove<BOARD_GROOVE_PRESETS;++groove) {
        for(unsigned energy=0;energy<3;++energy) {
            board_init();half=0;
            put(BOARD_MASTER,100,0);callback();
            put(BOARD_GROOVE_CUE,groove,0);callback();
            put(CP_SECTION,energy,0);callback();
            put(CP_START,0,0);callback();
            uint64_t square=0,count=0;
            unsigned peak=0;
            for(unsigned block=0;block<2068;++block) {
                unsigned done=half;
                callback();
                for(unsigned i=0;i<BOARD_FRAMES;++i) {
                    int32_t sample=board_dma[done][2*i]/BOARD_DAC_SCALE;
                    unsigned absolute=(unsigned)(sample<0?-sample:sample);
                    if(absolute>peak) peak=absolute;
                    square+=(uint64_t)sample*sample;
                    ++count;
                }
            }
            double rms=sqrt((double)square/count);
            printf("%u,%u,%u,%.2f,%.2f,%u\n",groove,energy,peak,
                   20.0*log10((peak?peak:1)/32768.0),
                   20.0*log10((rms?rms:1)/32768.0),board_stats.rail_samples);
        }
    }
#ifdef COMPAS_HANAN
    for(unsigned mode=0;mode<3;++mode) {
        board_init();half=0;
        put(BOARD_MASTER,100,0);callback();
        put(BOARD_GROOVE_CUE,1,0);callback();
        put(BOARD_HANAN_MODE,mode==0?HANAN_SOLO:HANAN_LAYER,0);callback();
        if(mode==2) {
            for(unsigned fx=0;fx<FX_PARAMS;++fx) {
                put(BOARD_FX,fx,fx==FX_TIEMPO?5:100);
                callback();
            }
        }
        put(CP_START,0,0);callback();
        uint64_t square=0,count=0;
        unsigned peak=0;
        for(unsigned block=0;block<2068;++block) {
            if(mode==2 && block%128==0) put(BOARD_RACK,(block/128)%RACK_SOUNDS,127);
            unsigned done=half;
            callback();
            for(unsigned i=0;i<BOARD_FRAMES;++i) {
                int32_t sample=board_dma[done][2*i]/BOARD_DAC_SCALE;
                unsigned absolute=(unsigned)(sample<0?-sample:sample);
                if(absolute>peak) peak=absolute;
                square+=(uint64_t)sample*sample;
                ++count;
            }
        }
        double rms=sqrt((double)square/count);
        printf("%s,0,%u,%.2f,%.2f,%u\n",
               mode==0?"kumbia-solo":mode==1?"kumbia-layer":"layer-fx-pads",
               peak,20.0*log10((peak?peak:1)/32768.0),
               20.0*log10((rms?rms:1)/32768.0),board_stats.rail_samples);
    }
#endif
}
