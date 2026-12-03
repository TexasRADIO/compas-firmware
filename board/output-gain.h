/* SPDX-License-Identifier: GPL-3.0-only
 * Compás PA output stage: bounded make-up gain with a block-peak ceiling.
 *
 * The song and 727/Kumbia mix stay intact. Quiet passages can use the spare
 * 12 dB of digital headroom; a hot hit lowers the gain for its whole 128-frame
 * block before any sample reaches the DAC. Recovery is slow enough that the
 * gain does not pump between the usual conga and bass hits. This stage runs
 * after ROOM/ECHO/GLUE and before Q15 -> codec conversion. */
#ifndef COMPAS_OUTPUT_GAIN_H
#define COMPAS_OUTPUT_GAIN_H
#include <stdint.h>

enum { OUTPUT_GAIN_Q12_ONE=4096u, OUTPUT_GAIN_Q12_MAX=16384u,
       OUTPUT_GAIN_CEILING=29204u, OUTPUT_GAIN_RELEASE=512u };
typedef struct { uint32_t gain_q12, limited_blocks; } OutputGain;

static inline void output_gain_reset(OutputGain *s)
{ s->gain_q12=OUTPUT_GAIN_Q12_MAX; s->limited_blocks=0; }

static inline void output_gain_process(OutputGain *s,int32_t *stereo,unsigned frames,
                                       unsigned master_q8)
{
    uint32_t peak=0;
    for(unsigned i=0;i<frames*2u;++i) {
        int32_t x=stereo[i];
        uint32_t a=(uint32_t)(x<0?-x:x);
        if(a>peak) peak=a;
    }
    /* The peak target follows VOLUME. A 50% physical master must remain
     * 6 dB quieter than 100%, even while this stage makes up song level. */
    uint32_t ceiling=OUTPUT_GAIN_CEILING*master_q8/256u;
    if(!ceiling) {
        for(unsigned i=0;i<frames*2u;++i) stereo[i]=0;
        s->gain_q12=OUTPUT_GAIN_Q12_MAX;
        return;
    }
    uint32_t wanted=peak ? ceiling*OUTPUT_GAIN_Q12_ONE/peak : OUTPUT_GAIN_Q12_MAX;
    if(wanted>OUTPUT_GAIN_Q12_MAX) wanted=OUTPUT_GAIN_Q12_MAX;
    if(wanted<s->gain_q12) s->gain_q12=wanted; /* attack within this block */
    else if(wanted>s->gain_q12) {
        uint32_t delta=wanted-s->gain_q12;
        s->gain_q12+=(delta+OUTPUT_GAIN_RELEASE-1u)/OUTPUT_GAIN_RELEASE;
    }
    if(s->gain_q12<OUTPUT_GAIN_Q12_MAX) ++s->limited_blocks;
    for(unsigned i=0;i<frames*2u;++i)
        stereo[i]=stereo[i]*(int32_t)s->gain_q12/(int32_t)OUTPUT_GAIN_Q12_ONE;
}
#endif
