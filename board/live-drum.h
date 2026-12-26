/* Original modal percussion for Compás. The same Player and group own either
 * a recorded hit or this struck body, never both. Parameters latch at strike.
 * Like BB07's circuit voices, derive all coefficients once per hit. */
#ifndef COMPAS_LIVE_DRUM_H
#define COMPAS_LIVE_DRUM_H
#include <stdint.h>
typedef struct {
    uint32_t phase[3], step[3], noise;
    int32_t env, rim, attack, loss, mix;
} LiveDrum;
enum { DRUM_MODEL, DRUM_TUNE, DRUM_BODY, DRUM_EDGE, DRUM_DAMP, DRUM_CONTROLS };
static uint8_t drum_knobs[DRUM_CONTROLS];
static void drum_defaults(void)
{
    drum_knobs[0]=0;
    drum_knobs[1]=drum_knobs[2]=drum_knobs[3]=drum_knobs[4]=50;
}
/* Four switchable sources. Other rack sounds always use the original bank. */
static unsigned drum_family(unsigned sound)
{
    return sound<2?1:sound<=4?2:sound<=6?4:sound<=8?8:0;
}
static unsigned drum_strike(LiveDrum *v,unsigned sound,unsigned velocity)
{
    /* Fundamental, first and second mode ratios / 100, damping, edge. */
    static const uint16_t profile[][5]={
        {412,153,235,42,57},{302,151,241,36,51},
        {291,162,253,114,83},{228,158,216,24,30},{171,153,214,22,24},
        {337,183,313,25,74},{251,182,296,22,69},
        {872,148,258,14,62},{612,153,251,15,56}
    };
    const uint16_t *p=profile[sound];
    uint32_t f=p[0]*(70u+drum_knobs[DRUM_TUNE]*3u/5u)/100u;
    v->phase[0]=v->phase[1]=v->phase[2]=0;
    v->step[0]=f*(4u*97392u); /* 2^32 / 11025 */
    v->step[1]=(v->step[0]/100u)*p[1];
    v->step[2]=(v->step[0]/100u)*p[2];
    v->noise=0x6417d421u+sound*973u;
    v->env=32767;
    v->mix=24+drum_knobs[DRUM_BODY];
    v->rim=12000+velocity*70;
    v->attack=(int)(p[4]*drum_knobs[DRUM_EDGE]*(velocity+64u)/64u);
    v->loss=(int)(p[3]*(40u+drum_knobs[DRUM_DAMP]*2u)/100u);
    return 44100;
}
static inline int32_t drum_wave(uint32_t phase)
{
    /* Q13 parabolic sine. x=(index%128)*256, y=x*(32768-x)>>15.
     * The second half has opposite polarity. */
    static const int16_t cycle[256]={
    0,254,504,750,992,1230,1464,1694,1920,2142,2360,2574,2784,2990,3192,3390,
    3584,3774,3960,4142,4320,4494,4664,4830,4992,5150,5304,5454,5600,5742,5880,6014,
    6144,6270,6392,6510,6624,6734,6840,6942,7040,7134,7224,7310,7392,7470,7544,7614,
    7680,7742,7800,7854,7904,7950,7992,8030,8064,8094,8120,8142,8160,8174,8184,8190,
    8192,8190,8184,8174,8160,8142,8120,8094,8064,8030,7992,7950,7904,7854,7800,7742,
    7680,7614,7544,7470,7392,7310,7224,7134,7040,6942,6840,6734,6624,6510,6392,6270,
    6144,6014,5880,5742,5600,5454,5304,5150,4992,4830,4664,4494,4320,4142,3960,3774,
    3584,3390,3192,2990,2784,2574,2360,2142,1920,1694,1464,1230,992,750,504,254,
    0,-254,-504,-750,-992,-1230,-1464,-1694,-1920,-2142,-2360,-2574,-2784,-2990,-3192,-3390,
    -3584,-3774,-3960,-4142,-4320,-4494,-4664,-4830,-4992,-5150,-5304,-5454,-5600,-5742,-5880,-6014,
    -6144,-6270,-6392,-6510,-6624,-6734,-6840,-6942,-7040,-7134,-7224,-7310,-7392,-7470,-7544,-7614,
    -7680,-7742,-7800,-7854,-7904,-7950,-7992,-8030,-8064,-8094,-8120,-8142,-8160,-8174,-8184,-8190,
    -8192,-8190,-8184,-8174,-8160,-8142,-8120,-8094,-8064,-8030,-7992,-7950,-7904,-7854,-7800,-7742,
    -7680,-7614,-7544,-7470,-7392,-7310,-7224,-7134,-7040,-6942,-6840,-6734,-6624,-6510,-6392,-6270,
    -6144,-6014,-5880,-5742,-5600,-5454,-5304,-5150,-4992,-4830,-4664,-4494,-4320,-4142,-3960,-3774,
    -3584,-3390,-3192,-2990,-2784,-2574,-2360,-2142,-1920,-1694,-1464,-1230,-992,-750,-504,-254,
    };
    return cycle[phase>>24];
}
/* One knot for four output frames. At maximum tuning the highest
 * resonant partial is below 3 kHz, inside the 5.5125 kHz Nyquist limit. */
static inline __attribute__((always_inline)) int32_t drum_knot(LiveDrum *v)
{
    int32_t hit=v->attack;
    v->phase[0]+=v->step[0]+(v->step[0]>>16)*(unsigned)(hit>>2);
    v->phase[1]+=v->step[1];
    v->phase[2]+=v->step[2];
    int32_t body=(drum_wave(v->phase[0])*v->mix)>>6;
    int32_t edge=(drum_wave(v->phase[1])*(104-((v->mix*43)>>6))+drum_wave(v->phase[2])*27)>>6;
    v->noise=v->noise*1664525u+1013904223u;
    int32_t y=(body*v->env+edge*v->rim+((int32_t)(v->noise>>17)-16384)*hit)>>15;
    v->env-=(v->env*v->loss+16383)>>14;
    v->rim-=(v->rim*(v->loss+20)+16383)>>14;
    v->attack-=(hit*35+511)>>9;
    return y>32767?32767:y< -32768?-32768:y;
}
#endif
