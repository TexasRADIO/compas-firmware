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

/* What the last scan or commit left in each sector; size 0 is no usable copy. */
static Record records[2];
static unsigned sizes[2],newest;

/* Undo never erases. Each undo or redo programs one more word behind the
 * newest copy's header, so a power cut leaves either the old or the new
 * choice, and an odd count means the show before that copy is the open one. */
enum { MARKS_OFFSET=16, MARKS=32, READ_TRIES=3 };

/* A read can fail once while the flash settles. Only a fault that repeats
 * may keep a saved show closed. */
static int read_again(uint32_t off,void *dest,unsigned size)
{
    int failed=1;
    for(unsigned i=0;i<READ_TRIES && failed;++i) failed=store_read(off,dest,size);
    return failed;
}

static unsigned payload_ok(unsigned copy)
{
    for(unsigned i=0;i<READ_TRIES;++i)
        if(!store_read(address(copy)+STORE_PAGE,payload,sizes[copy]) &&
           checksum(records[copy].generation,sizes[copy])==records[copy].crc) return 1;
    return 0;
}

static unsigned marks(unsigned copy)
{
    uint32_t words[MARKS];
    unsigned count=0;
    if(read_again(address(copy)+MARKS_OFFSET,words,sizeof words)) return 0;
    while(count<MARKS && words[count]!=UINT32_MAX) ++count;
    return count;
}

/* The factory show came before the first save. */
static unsigned factory_before(unsigned copy)
{ return !sizes[copy^1u] && records[copy].generation==1; }

/* Load one checked copy into the board. */
static unsigned adopt(unsigned copy)
{
    const Record *record=&records[copy];
    unsigned size=sizes[copy];
    if(!size || !payload_ok(copy)) return 0;
    unsigned legacy=legacy_record(record),set_bytes=legacy?BOARD_SET_V1_BYTES:BOARD_SET_BYTES;
    board_init();
#ifdef COMPAS_CPS7
    uint8_t timing[CPS7_TIMING_BYTES];
    unsigned expressive=record->magic==EXPRESSIVE_MAGIC;
    if(expressive) {
        for(unsigned i=0;i<CPS7_TIMING_BYTES;++i)timing[i]=payload[CPS7_BASE_BYTES+i];
        if(!cps7_timing_valid(timing) || !cps7_unpack_base(payload))return 0;
    }
#endif
    if(legacy ? !board_store_load_v1(payload) : !board_store_load(payload)) return 0;
    if(size>=set_bytes+BOARD_RHYTHM_SLOTS_BYTES &&
       board_rhythm_slots_load(payload+set_bytes,BOARD_RHYTHM_SLOTS_BYTES)) return 0;
#ifdef COMPAS_CPS7
    if(expressive && board_expression_load(timing))return 0;
#ifdef COMPAS_HANAN
    if(expressive && (!board_kumbia_restore(payload+STORE_SHOW_BYTES) ||
       !board_kumbia_level_set(payload[STORE_SHOW_BYTES+KUMBIA_SETTINGS])))return 0;
#endif
#endif
#ifdef COMPAS_HANAN
    if((record->magic==KIT_MAGIC || record->magic==KIT_V2_MAGIC) &&
       !board_kumbia_restore(payload+STORE_SHOW_BYTES)) return 0;
    if(record->magic==KIT_MAGIC && !board_kumbia_level_set(payload[STORE_SHOW_BYTES+KUMBIA_SETTINGS])) return 0;
    if(record->magic==KIT_V1_MAGIC && !board_kumbia_restore(payload+STORE_SHOW_V1_BYTES)) return 0;
#endif
    current=copy;generation=record->generation;
    return 1;
}

static void open_factory(void)
{
    board_init();
    current=NO_COPY;generation=0;
}

void store_boot(void)
{
    /* Boot-only: no audio IRQ or user commands exist yet. A failed candidate
     * may have loaded its songs before its attachments fail validation, so
     * reset the owner before each attempt and after both candidates fail. */
    unsigned first=0;
    protected_copies=0;
    for(unsigned i=0;i<2;++i) {
        sizes[i]=0;records[i]=(Record){0,0,0};
        if(read_again(address(i),&records[i],sizeof records[i])) {
            protected_copies|=1u<<i;continue;
        }
        sizes[i]=record_size(&records[i]);
        if(!sizes[i]) {
            if(records[i].magic!=UINT32_MAX)protected_copies|=1u<<i;
        } else if(!payload_ok(i)) {
            protected_copies|=1u<<i;sizes[i]=0;
        }
    }
    if(sizes[1]) {
        uint32_t advance=records[1].generation-records[0].generation;
        if(!sizes[0] || (advance && advance<0x80000000u)) first=1;
    }
    newest=first;
    if(sizes[newest] && !protected_copies && (marks(newest)&1u)) {
        if(factory_before(newest)) { open_factory();return; }
        if(sizes[newest^1u]) first^=1u;
    }
    for(unsigned attempt=0;attempt<2;++attempt) {
        unsigned copy=first^attempt;
        if(!sizes[copy])continue;
        /* A candidate stays protected until all of its owners accept it,
         * including semantic validation behind a valid outer checksum. */
        protected_copies|=1u<<copy;
        if(!adopt(copy))continue;
        protected_copies&=~(1u<<copy);
        return;
    }
    open_factory();
}

/* One more mark on the newest copy; what the flash now holds decides. */
static unsigned mark(void)
{
    const unsigned count=marks(newest);
    const uint32_t zero=0;
    if(count>=MARKS) return 0;
    (void)store_program(address(newest)+MARKS_OFFSET+4u*count,&zero,sizeof zero);
    return marks(newest)==count+1u;
}

unsigned store_undo(void)
{
    if(protected_copies || !sizes[newest]) return CP_RANGE;
    const unsigned from=current,redo=current!=newest,target=redo?newest:newest^1u;
    const unsigned factory=!redo && factory_before(newest);
    /* Check first, then mark, then load: a refusal changes nothing. */
    if(!factory && (!sizes[target] || !payload_ok(target))) return CP_RANGE;
    if(!mark()) return CP_RANGE;
    if(factory) open_factory();
    else if(!adopt(target)) {
        (void)mark();
        if(from==NO_COPY || !adopt(from)) open_factory();
        return CP_RANGE;
    }
    return redo ? BOARD_SAVED : BOARD_UNDONE;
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
    sizes[copy]=0;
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
    records[copy]=record;sizes[copy]=WRITE_BYTES;
    current=newest=copy;generation=record.generation;
    return BOARD_SAVED;
}
