#ifndef COMPAS_SHOW_CODEC_H
#define COMPAS_SHOW_CODEC_H
#include <stdint.h>

/* CPS7 codec, foreground only. The C7R1 header, CRC and slot metadata remain
 * byte-exact; only the 480 three-state cells change representation. Five base-3
 * digits occupy one byte (0..242). No dictionary or density assumption. */
enum {
    CPS7_SLOTS=16, CPS7_LANES=15, CPS7_STEPS=32,
    CPS7_OLD_SLOT_BYTES=151, CPS7_SLOT_BYTES=127,
    CPS7_GRID_BYTES=96, CPS7_TIMING_EVENTS=128,
    CPS7_TIMING_BYTES=18+3*CPS7_TIMING_EVENTS,
    CPS7_SET_BYTES=1376, CPS7_KIT_BYTES=5,
    CPS7_OLD_BYTES=CPS7_SET_BYTES+CPS7_SLOTS*CPS7_OLD_SLOT_BYTES+CPS7_KIT_BYTES,
    CPS7_BASE_BYTES=CPS7_SET_BYTES+CPS7_SLOTS*CPS7_SLOT_BYTES+CPS7_KIT_BYTES,
    CPS7_BYTES=CPS7_BASE_BYTES+CPS7_TIMING_BYTES
};
_Static_assert(CPS7_BYTES<=4096-256,"CPS7 payload fits existing journal sector");

static inline uint32_t cps7_word(const uint8_t *p)
{ return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24; }

static inline void cps7_put_word(uint8_t *p,uint32_t value)
{ for(unsigned i=0;i<4;++i)p[i]=(uint8_t)(value>>(8u*i)); }

/* The caller supplies separate 151- and 127-byte slots. Invalid masks are
 * refused before changing output; full C7R1 semantic/CRC validation belongs
 * to the existing board importer after decompression. */
static inline int cps7_pack_slot(uint8_t *out,const uint8_t *in)
{
    for(unsigned lane=0;lane<CPS7_LANES;++lane)
        if(cps7_word(in+20+lane*8)&~cps7_word(in+16+lane*8))return 0;
    for(unsigned i=0;i<16;++i)out[i]=in[i];
    for(unsigned group=0;group<CPS7_GRID_BYTES;++group) {
        unsigned value=0,power=1;
        for(unsigned digit=0;digit<5;++digit) {
            unsigned cell=group*5+digit,lane=cell/32,step=cell%32;
            unsigned hit=(in[16+lane*8+step/8]>>(step%8))&1u;
            unsigned acc=(in[20+lane*8+step/8]>>(step%8))&1u;
            value+=(hit+acc)*power;power*=3;
        }
        out[16+group]=(uint8_t)value;
    }
    for(unsigned i=136;i<CPS7_OLD_SLOT_BYTES;++i)out[i-24]=in[i];
    return 1;
}

static inline int cps7_unpack_slot(uint8_t *out,const uint8_t *in)
{
    for(unsigned i=0;i<CPS7_GRID_BYTES;++i)if(in[16+i]>242)return 0;
    for(unsigned i=0;i<16;++i)out[i]=in[i];
    for(unsigned i=16;i<136;++i)out[i]=0;
    for(unsigned group=0;group<CPS7_GRID_BYTES;++group) {
        unsigned value=in[16+group];
        for(unsigned digit=0;digit<5;++digit) {
            unsigned cell=group*5+digit,lane=cell/32,step=cell%32;
            unsigned state=value%3;value/=3;
            if(state)out[16+lane*8+step/8]|=(uint8_t)(1u<<(step%8));
            if(state==2)out[20+lane*8+step/8]|=(uint8_t)(1u<<(step%8));
        }
    }
    for(unsigned i=112;i<CPS7_SLOT_BYTES;++i)out[i+24]=in[i];
    return 1;
}

/* In-place base conversion. Validate every slot before mutating anything.
 * Extension bytes are owned separately and must be read before expansion. */
static inline int cps7_pack_base(uint8_t *bytes)
{
    for(unsigned s=0;s<CPS7_SLOTS;++s)for(unsigned lane=0;lane<CPS7_LANES;++lane) {
        const uint8_t *p=bytes+CPS7_SET_BYTES+s*CPS7_OLD_SLOT_BYTES+16+lane*8;
        if(cps7_word(p+4)&~cps7_word(p))return 0;
    }
    uint8_t slot[CPS7_OLD_SLOT_BYTES];
    for(unsigned s=0;s<CPS7_SLOTS;++s) {
        for(unsigned i=0;i<sizeof slot;++i)slot[i]=bytes[CPS7_SET_BYTES+s*sizeof slot+i];
        (void)cps7_pack_slot(bytes+CPS7_SET_BYTES+s*CPS7_SLOT_BYTES,slot);
    }
    for(unsigned i=0;i<CPS7_KIT_BYTES;++i)
        bytes[CPS7_BASE_BYTES-CPS7_KIT_BYTES+i]=bytes[CPS7_OLD_BYTES-CPS7_KIT_BYTES+i];
    return 1;
}

static inline int cps7_unpack_base(uint8_t *bytes)
{
    for(unsigned s=0;s<CPS7_SLOTS;++s)for(unsigned i=0;i<CPS7_GRID_BYTES;++i)
        if(bytes[CPS7_SET_BYTES+s*CPS7_SLOT_BYTES+16+i]>242)return 0;
    for(unsigned i=0;i<CPS7_KIT_BYTES;++i)
        bytes[CPS7_OLD_BYTES-CPS7_KIT_BYTES+i]=bytes[CPS7_BASE_BYTES-CPS7_KIT_BYTES+i];
    uint8_t slot[CPS7_SLOT_BYTES];
    for(unsigned s=CPS7_SLOTS;s--;) {
        for(unsigned i=0;i<sizeof slot;++i)slot[i]=bytes[CPS7_SET_BYTES+s*sizeof slot+i];
        (void)cps7_unpack_slot(bytes+CPS7_SET_BYTES+s*CPS7_OLD_SLOT_BYTES,slot);
    }
    return 1;
}

/* Wire extension: version=1, event count, 16 Tighten amounts, 128 sorted
 * 24-bit entries. Bits 0..12 key=(slot*15+lane)*32+step; bits 13..19
 * offset+48; bit 20 flam; bits 21..23 zero. Unused entries must be zero.
 * Explicit zero-offset flams are valid; entirely neutral entries are not. */
static inline int cps7_timing_valid(const uint8_t *p)
{
    if(p[0]!=1 || p[1]>CPS7_TIMING_EVENTS)return 0;
    for(unsigned s=0;s<CPS7_SLOTS;++s)if(p[2+s]>100)return 0;
    unsigned previous=0;
    for(unsigned i=0;i<CPS7_TIMING_EVENTS;++i) {
        const uint8_t *e=p+18+3*i;
        uint32_t word=(uint32_t)e[0]|(uint32_t)e[1]<<8|(uint32_t)e[2]<<16;
        if(i>=p[1]) { if(word)return 0;continue; }
        unsigned key=word&8191u,offset=(word>>13)&127u;
        if(word>>21 || key>=CPS7_SLOTS*CPS7_LANES*CPS7_STEPS || offset>96 ||
           (i && key<=previous) || (offset==48 && !(word&(1u<<20))))return 0;
        previous=key;
    }
    return 1;
}

static inline void cps7_timing_empty(uint8_t *p)
{
    for(unsigned i=0;i<CPS7_TIMING_BYTES;++i)p[i]=0;
    p[0]=1;
}

/* Edit one entry atomically. 1=accepted, 0=capacity, -1=invalid. A neutral
 * edit removes its entry, freeing capacity. Existing entries remain editable
 * even when full. The source must be a previously validated extension. */
static inline int cps7_timing_put(uint8_t *p,unsigned key,int offset,unsigned flam)
{
    if(key>=CPS7_SLOTS*CPS7_LANES*CPS7_STEPS || offset < -48 || offset > 48 ||
       flam>1 || p[0]!=1 || p[1]>CPS7_TIMING_EVENTS)return -1;
    unsigned n=p[1],at=0,found=0;
    for(;at<n;++at) {
        unsigned old=(p[18+3*at]|(unsigned)p[19+3*at]<<8)&8191u;
        if(old>=key) {found=old==key;break;}
    }
    if(!offset && !flam) {
        if(found) {
            for(unsigned i=18+3*at;i<18+3*(n-1);++i)p[i]=p[i+3];
            for(unsigned i=18+3*(n-1);i<18+3*n;++i)p[i]=0;
            --p[1];
        }
        return 1;
    }
    if(!found) {
        if(n==CPS7_TIMING_EVENTS)return 0;
        for(unsigned i=18+3*n;i>18+3*at;--i)p[i+2]=p[i-1];
        ++p[1];
    }
    uint32_t word=key|((uint32_t)(offset+48)<<13)|(flam<<20);
    for(unsigned i=0;i<3;++i)p[18+3*at+i]=(uint8_t)(word>>(8*i));
    return 1;
}

static inline uint32_t cps7_timing_word(const uint8_t *p,unsigned i)
{ const uint8_t *e=p+18+3*i;return (uint32_t)e[0]|(uint32_t)e[1]<<8|(uint32_t)e[2]<<16; }

/* Work takes use slot-zero keys; the saved pool uses real slot keys. */
static inline void cps7_take_recall(uint8_t *take,const uint8_t *saved,unsigned slot)
{
    cps7_timing_empty(take);
    if(slot>=CPS7_SLOTS)return;
    take[2]=saved[2+slot];
    for(unsigned i=0;i<saved[1];++i) {
        uint32_t word=cps7_timing_word(saved,i);unsigned key=word&8191u;
        if(key/480u==slot)(void)cps7_timing_put(take,key%480u,(int)((word>>13)&127u)-48,(word>>20)&1u);
    }
}

static inline unsigned cps7_slot_count(const uint8_t *saved,unsigned slot)
{
    unsigned count=0;
    for(unsigned i=0;i<saved[1];++i)if((cps7_timing_word(saved,i)&8191u)/480u==slot)++count;
    return count;
}

static inline int cps7_take_fits(const uint8_t *saved,const uint8_t *take,unsigned slot)
{
    return slot<CPS7_SLOTS && saved[1]-cps7_slot_count(saved,slot)+take[1]<=CPS7_TIMING_EVENTS;
}

/* Replace exactly one saved slot. Preflight makes refusal atomic. Inputs are
 * validated, distinct buffers. All other songs retain their timing. */
static inline int cps7_take_save(uint8_t *saved,const uint8_t *take,unsigned slot)
{
    if(!cps7_take_fits(saved,take,slot))return 0;
    for(unsigned i=0;i<saved[1];) {
        unsigned key=cps7_timing_word(saved,i)&8191u;
        if(key/480u==slot)(void)cps7_timing_put(saved,key,0,0);
        else ++i;
    }
    saved[2+slot]=take[2];
    for(unsigned i=0;i<take[1];++i) {
        uint32_t word=cps7_timing_word(take,i);
        (void)cps7_timing_put(saved,slot*480u+(word&8191u),(int)((word>>13)&127u)-48,(word>>20)&1u);
    }
    return 1;
}
#endif
