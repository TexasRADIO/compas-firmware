#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "show-codec.h"

static uint32_t rng=71;
static uint32_t random_word(void)
{ rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng; }

int main(void)
{
    uint8_t original[CPS7_OLD_BYTES],storage[CPS7_BYTES+2],slot[151],packed[127],back[151];
    /* Exhaust every five-cell state (including groups across lane boundaries). */
    for(unsigned v=0;v<243;++v) {
        memset(packed,0,sizeof packed);
        for(unsigned i=16;i<112;++i)packed[i]=(uint8_t)v;
        assert(cps7_unpack_slot(slot,packed));
        uint8_t again[127];assert(cps7_pack_slot(again,slot));
        assert(!memcmp(again,packed,sizeof packed));
    }
    for(unsigned iteration=0;iteration<1000;++iteration) {
        for(unsigned i=0;i<sizeof original;++i)original[i]=(uint8_t)random_word();
        for(unsigned s=0;s<16;++s)for(unsigned lane=0;lane<15;++lane) {
            uint8_t *p=original+CPS7_SET_BYTES+s*151+16+lane*8;
            uint32_t hits=iteration==0?0:iteration==1?~0u:random_word();
            cps7_put_word(p,hits);cps7_put_word(p+4,random_word()&hits);
        }
        memset(storage,0xa5,sizeof storage);memcpy(storage+1,original,sizeof original);
        assert(cps7_pack_base(storage+1));
        cps7_timing_empty(storage+1+CPS7_BASE_BYTES);
        assert(cps7_timing_valid(storage+1+CPS7_BASE_BYTES));
        assert(cps7_unpack_base(storage+1));
        assert(!memcmp(storage+1,original,sizeof original));
        assert(storage[0]==0xa5 && storage[sizeof storage-1]==0xa5);
    }
    memset(slot,0,sizeof slot);slot[20]=1;memset(packed,0x5a,sizeof packed);
    assert(!cps7_pack_slot(packed,slot));
    for(unsigned i=0;i<sizeof packed;++i)assert(packed[i]==0x5a);
    for(unsigned v=243;v<256;++v) {
        memset(packed,0,sizeof packed);packed[111]=(uint8_t)v;
        memset(back,0x5a,sizeof back);assert(!cps7_unpack_slot(back,packed));
        for(unsigned i=0;i<sizeof back;++i)assert(back[i]==0x5a);
    }
    uint8_t extension[CPS7_TIMING_BYTES];cps7_timing_empty(extension);
    assert(cps7_timing_valid(extension));extension[1]=128;
    for(unsigned i=0;i<128;++i) {
        uint32_t word=i|((i%97u)<<13)|(1u<<20);
        for(unsigned b=0;b<3;++b)extension[18+3*i+b]=(uint8_t)(word>>(8*b));
    }
    assert(cps7_timing_valid(extension));
    extension[1]=129;assert(!cps7_timing_valid(extension));extension[1]=128;
    extension[2]=101;assert(!cps7_timing_valid(extension));extension[2]=100;
    extension[18+3]=0;assert(!cps7_timing_valid(extension)); /* duplicate key */
    cps7_timing_empty(extension);extension[21]=1;assert(!cps7_timing_valid(extension));
    cps7_timing_empty(extension);
    for(unsigned i=128;i--;)assert(cps7_timing_put(extension,i*2,-48+(int)(i%97),1)==1);
    assert(cps7_timing_valid(extension) && extension[1]==128);
    uint8_t saved[sizeof extension];memcpy(saved,extension,sizeof saved);
    assert(cps7_timing_put(extension,1,12,0)==0);
    assert(!memcmp(saved,extension,sizeof saved)); /* refusal never loses a take */
    assert(cps7_timing_put(extension,254,-49,0)==-1);
    assert(!memcmp(saved,extension,sizeof saved));
    assert(cps7_timing_put(extension,254,33,0)==1); /* update while full */
    assert(cps7_timing_valid(extension));
    assert(cps7_timing_put(extension,0,0,0)==1 && extension[1]==127);
    assert(cps7_timing_put(extension,1,1,0)==1 && extension[1]==128);
    assert(cps7_timing_valid(extension));
    for(unsigned i=0;i<7680;++i)assert(cps7_timing_put(extension,i,0,0)==1);
    assert(cps7_timing_valid(extension) && !extension[1]);
    printf("CPS7 codec: 243 cell groups, 1000 full shows, dense/empty/random exact; %u bytes, %u spare.\n",
           CPS7_BYTES,3840-CPS7_BYTES);
    return 0;
}
