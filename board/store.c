#include "store.h"

/* CPS1–CPS3 are import-only layouts: CPS1 was a set without attachments,
 * CPS2 a v1 show and CPS3 its Kumbia variant.  A 48-step project makes the
 * song record one byte larger, so new commits use a distinct envelope. */
enum { SONG_V1_MAGIC=0x31535043, SHOW_V1_MAGIC=0x32535043,
       KIT_V1_MAGIC=0x33535043, SHOW_MAGIC=0x34535043, NO_COPY=2,
       STORE_SHOW_V1_BYTES=BOARD_SET_V1_BYTES+BOARD_RHYTHM_SLOTS_BYTES };
#ifdef COMPAS_HANAN
enum { KIT_V2_MAGIC=0x35535043, KIT_MAGIC=0x36535043, RECORD_MAGIC=KIT_MAGIC,
       RECORD_BYTES=STORE_SHOW_BYTES+KUMBIA_SETTINGS+1 };
#else
enum { RECORD_MAGIC=SHOW_MAGIC, RECORD_BYTES=STORE_SHOW_BYTES };
#endif
typedef struct { uint32_t magic, generation, crc; } Record;
#ifdef COMPAS_CPS7
enum { EXPRESSIVE_MAGIC=0x37535043, WRITE_BYTES=CPS7_BYTES, WRITE_MAGIC=EXPRESSIVE_MAGIC };
static uint8_t payload[CPS7_BYTES];
#else
enum { WRITE_BYTES=RECORD_BYTES, WRITE_MAGIC=RECORD_MAGIC };
static uint8_t payload[RECORD_BYTES];
#endif
static unsigned current;
static uint32_t generation;
/* Never turn an unreadable or newer saved show into an erased sector.
 * A blank header is an unpublished/torn write and remains reclaimable. */
static unsigned protected_copies;

_Static_assert(WRITE_BYTES<=STORE_SECTOR-STORE_PAGE,"Compás show fits one NOR sector");

static uint32_t checksum(uint32_t sequence,unsigned size)
{
    uint32_t crc=~0u;
    for(unsigned i=0;i<4u+size;++i) {
        crc^=i<4 ? (sequence>>(8u*i))&255u : payload[i-4];
        for(unsigned bit=0;bit<8;++bit)
            crc=(crc>>1)^((crc&1u)?0xedb88320u:0u);
    }
    return ~crc;
}

static unsigned address(unsigned copy) { return copy ? STORE_B : STORE_A; }
static unsigned record_size(const Record *record)
{
#ifdef COMPAS_CPS7
    if(record->magic==EXPRESSIVE_MAGIC)return CPS7_BYTES;
#endif
#ifdef COMPAS_HANAN
    if(record->magic==KIT_MAGIC) return RECORD_BYTES;
    if(record->magic==KIT_V2_MAGIC) return STORE_SHOW_BYTES+KUMBIA_SETTINGS;
    if(record->magic==KIT_V1_MAGIC) return STORE_SHOW_V1_BYTES+KUMBIA_SETTINGS;
#endif
    return record->magic==SHOW_MAGIC ? STORE_SHOW_BYTES :
           record->magic==SHOW_V1_MAGIC ? STORE_SHOW_V1_BYTES :
           record->magic==SONG_V1_MAGIC ? BOARD_SET_V1_BYTES : 0;
}

static unsigned legacy_record(const Record *record)
{ return record->magic==SONG_V1_MAGIC || record->magic==SHOW_V1_MAGIC || record->magic==KIT_V1_MAGIC; }

void store_boot(void)
{
    /* Boot-only: no audio IRQ or user commands exist yet. A failed candidate
     * may have loaded its songs before its attachments fail validation, so
     * reset the owner before each attempt and after both candidates fail. */
    Record records[2]={{0,0,0},{0,0,0}};
    unsigned sizes[2],first=0;
    current=NO_COPY;generation=0;protected_copies=0;
    for(unsigned i=0;i<2;++i) {
        sizes[i]=0;
        if(store_read(address(i),&records[i],sizeof records[i])) {
            protected_copies|=1u<<i;continue;
        }
        sizes[i]=record_size(&records[i]);
        if(!sizes[i]) {
            if(records[i].magic!=UINT32_MAX)protected_copies|=1u<<i;
        } else if(store_read(address(i)+STORE_PAGE,payload,sizes[i]) ||
                  checksum(records[i].generation,sizes[i])!=records[i].crc) {
            protected_copies|=1u<<i;sizes[i]=0;
        }
    }
    if(sizes[1]) {
        uint32_t advance=records[1].generation-records[0].generation;
        if(!sizes[0] || (advance && advance<0x80000000u)) first=1;
    }
    for(unsigned attempt=0;attempt<2;++attempt) {
        unsigned copy=first^attempt,size=sizes[copy];
        const Record *record=&records[copy];
        if(!size)continue;
        /* A candidate stays protected until all of its owners accept it,
         * including semantic validation behind a valid outer checksum. */
        protected_copies|=1u<<copy;
        if(store_read(address(copy)+STORE_PAGE,payload,size) ||
           checksum(record->generation,size)!=record->crc) continue;
        unsigned legacy=legacy_record(record),set_bytes=legacy?BOARD_SET_V1_BYTES:BOARD_SET_BYTES;
        board_init();
#ifdef COMPAS_CPS7
        uint8_t timing[CPS7_TIMING_BYTES];
        unsigned expressive=record->magic==EXPRESSIVE_MAGIC;
        if(expressive) {
            for(unsigned i=0;i<CPS7_TIMING_BYTES;++i)timing[i]=payload[CPS7_BASE_BYTES+i];
            if(!cps7_timing_valid(timing) || !cps7_unpack_base(payload))continue;
        }
#endif
        if(legacy ? !board_store_load_v1(payload) : !board_store_load(payload)) continue;
        if(size>=set_bytes+BOARD_RHYTHM_SLOTS_BYTES &&
           board_rhythm_slots_load(payload+set_bytes,BOARD_RHYTHM_SLOTS_BYTES)) continue;
#ifdef COMPAS_CPS7
        if(expressive && board_expression_load(timing))continue;
#ifdef COMPAS_HANAN
        if(expressive && (!board_kumbia_restore(payload+STORE_SHOW_BYTES) ||
           !board_kumbia_level_set(payload[STORE_SHOW_BYTES+KUMBIA_SETTINGS])))continue;
#endif
#endif
#ifdef COMPAS_HANAN
        if((record->magic==KIT_MAGIC || record->magic==KIT_V2_MAGIC) &&
           !board_kumbia_restore(payload+STORE_SHOW_BYTES)) continue;
        if(record->magic==KIT_MAGIC && !board_kumbia_level_set(payload[STORE_SHOW_BYTES+KUMBIA_SETTINGS])) continue;
        if(record->magic==KIT_V1_MAGIC && !board_kumbia_restore(payload+STORE_SHOW_V1_BYTES)) continue;
#endif
        protected_copies&=~(1u<<copy);
        current=copy;generation=record->generation;
        return;
    }
    board_init();
}

unsigned store_commit(void)
{
    if(!board_store_pull(payload)) return 0;
    /* In-memory SAVE remains available and exportable. A protected journal
     * needs recovery/export, not an automatic attempt to replace its data. */
    if(protected_copies)return BOARD_SESSION;
    /* Materialize untouched factory slots too: a later factory bank must not
     * silently change the running order in an already saved show. */
    if(!board_store_snapshot(payload) ||
       board_rhythm_slots_export(payload+BOARD_SET_BYTES,BOARD_RHYTHM_SLOTS_BYTES)) return BOARD_SESSION;
#ifdef COMPAS_HANAN
    board_kumbia_export(payload+STORE_SHOW_BYTES);
    payload[STORE_SHOW_BYTES+KUMBIA_SETTINGS]=(uint8_t)board_kumbia_level();
#endif
#ifdef COMPAS_CPS7
#ifndef COMPAS_HANAN
    for(unsigned i=STORE_SHOW_BYTES;i<CPS7_OLD_BYTES;++i)payload[i]=0;
#endif
    if(!cps7_pack_base(payload) || board_expression_export(payload+CPS7_BASE_BYTES))return BOARD_SESSION;
#endif
    unsigned copy=current==0 ? 1u : 0u;
    unsigned base=address(copy);
    Record record={WRITE_MAGIC,generation+1u,checksum(generation+1u,WRITE_BYTES)};
    if(store_erase(base)) return BOARD_SESSION;
    for(unsigned off=0;off<sizeof payload;off+=STORE_PAGE) {
        unsigned size=sizeof payload-off;
        if(size>STORE_PAGE) size=STORE_PAGE;
        if(store_program(base+STORE_PAGE+off,payload+off,size)) return BOARD_SESSION;
    }
    if(store_read(base+STORE_PAGE,payload,sizeof payload) || checksum(record.generation,sizeof payload)!=record.crc ||
       store_program(base,&record,sizeof record)) return BOARD_SESSION;
    Record check;
    if(store_read(base,&check,sizeof check) || check.magic!=record.magic ||
       check.generation!=record.generation || check.crc!=record.crc) return BOARD_SESSION;
    current=copy;generation=record.generation;
    return BOARD_SAVED;
}
