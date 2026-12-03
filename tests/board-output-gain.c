#include "output-gain.h"
#include <assert.h>
#include <stdint.h>

int main(void)
{
    OutputGain g;
    output_gain_reset(&g);
    int32_t quiet[]={1000,-1000,3000,-3000};
    output_gain_process(&g,quiet,2,256);
    assert(quiet[0]==4000 && quiet[1]==-4000 && quiet[2]==12000);
    assert(g.gain_q12==OUTPUT_GAIN_Q12_MAX && !g.limited_blocks);

    /* A hot transient is held below the ceiling without hard clipping. */
    int32_t hot[]={32767,-32768,0,0};
    output_gain_process(&g,hot,2,256);
    assert(hot[0]<=OUTPUT_GAIN_CEILING && hot[1]>=-(int32_t)OUTPUT_GAIN_CEILING);
    assert(g.gain_q12<OUTPUT_GAIN_Q12_ONE && g.limited_blocks==1);

    /* A quiet following block recovers gradually, not all at once. */
    uint32_t after_hot=g.gain_q12;
    int32_t tail[]={1000,1000};
    output_gain_process(&g,tail,1,256);
    assert(g.gain_q12>after_hot && g.gain_q12<OUTPUT_GAIN_Q12_MAX);

    /* Physical master still controls overall level. */
    output_gain_reset(&g);
    int32_t half[]={5000,-5000};
    output_gain_process(&g,half,1,128);
    assert(half[0]<=(int32_t)(OUTPUT_GAIN_CEILING/2u) && half[0]>0);
    int32_t mute[]={4000,-4000};
    output_gain_process(&g,mute,1,0);
    assert(mute[0]==0 && mute[1]==0);
    return 0;
}
