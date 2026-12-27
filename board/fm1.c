/* SPDX-License-Identifier: GPL-3.0-only
 * Offline FM-1 adapter. The original register definitions, IRQ entry and
 * ST7789 driver are consumed from the pinned Felucca BSP (see board/BSP.json).
 */
#include "flash-chips.h"
#include "panel.h"
#include "recovery.h"
#include "fm1_adc.h"
#include "fm1_audio.h"
/* A 5 kHz matrix tick leaves audio and LCD work room. Keep the glow pulse's
 * fraction of a column period and the button refresh above visible flicker. */
#define FM1_LED_TICK_US 200u
#define FM1_LED_DIM_NS 6400u
#define FM1_LED_MID_N 4u
#include "fm1_input.h"
#include "fm1_timer.h"
#include "fm1_lcd_hw.h"
#include "fm1_sys.h"
#include "lcd.c"
/* TIMER5 keeps the matrix scan running while SPI DMA owns a drawing stripe.
 * Keep the stage hook as a no-op so the foreground never runs a second scan. */
static void scan_during_transfer(unsigned pixels)
{
    (void)pixels; /* TIMER5 scans throughout LCD transfers. */
}
#define STAGE_TRANSFER_POLL(pixels) scan_during_transfer(pixels)
#include "stage.c"
#undef STAGE_TRANSFER_POLL
#ifdef COMPAS_EMU_STORE
#include "store.h"
#ifdef COMPAS_USB
#include "usb/identity.h"
#define FL_RANGE_OK(off,n) (FL_IN(off,n,STORE_A,STORE_B+STORE_SECTOR) || \
                            FL_IN(off,n,COMPAS_OTA_START,COMPAS_OTA_END))
#else
#define FL_RANGE_OK(off,n) FL_IN(off,n,STORE_A,STORE_B+STORE_SECTOR)
#endif
#include "fm1_flash.h"
extern uint32_t _rt_start[], _rt_end[], _rt_load[];
static unsigned store_enabled;
#endif

extern uint32_t _bss_start[], _bss_end[], _pool_start[], _pool_end[];
extern uint32_t _data_start[], _data_end[], _data_load[];
extern uint32_t _sstack_lo[], _sstack_top[];
extern void isr_alnk0(void);
extern void isr_timer5(void);
static Panel panel;
static volatile RecoveryGuard recovery_guard __attribute__((section(".noinit")));
volatile uint32_t compas_supervisor_watermark;
volatile uint32_t compas_foreground_paint_ticks;
enum { STACK_PATTERN=0x5ca17 };
static PanelKeys screen_keys;
static uint8_t dim_keys[FM1_NCOL], bright_keys[FM1_NCOL], queued_keys[FM1_NCOL];
static uint8_t button_keys[FM1_NCOL];

static void update_key_map(PanelKeys map)
{
    if(screen_keys.parts==map.parts && screen_keys.upper==map.upper &&
       screen_keys.pads==map.pads && screen_keys.active==map.active &&
       screen_keys.queued==map.queued && screen_keys.enabled==map.enabled) return;
    screen_keys=map;
    for(unsigned col=0;col<FM1_NCOL;++col) {
        unsigned dim=0, bright=0, queued=0, buttons=0;
        for(unsigned row=1;row<5;++row) {
            int id=FM1_KEYMAP[row][col];
            if(id>=0 && id<14) { buttons|=1u<<row; continue; }
            if(id<0) continue;
            unsigned note=1u<<(id-14);
            if(note&(map.parts|map.upper|map.pads)) dim|=1u<<row;
            if(note&(map.active|map.enabled)) bright|=1u<<row;
            if(note&map.queued) queued|=1u<<row;
        }
        dim_keys[col]=(uint8_t)dim;
        bright_keys[col]=(uint8_t)bright;
        queued_keys[col]=(uint8_t)queued;
        button_keys[col]=(uint8_t)buttons;
    }
}

static void update_key_lights(uint32_t now,unsigned rapid)
{
    unsigned pulse=(now/(rapid?1440000u:2880000u))&1u;
    for(unsigned col=0;col<FM1_NCOL;++col) {
        fm1_led[col]=bright_keys[col] | (pulse?queued_keys[col]:0u);
        /* Button legends need a steady floor between their middle-level
         * frames. The HAL combines DIM and MID without an extra scan. */
        fm1_led_dim[col]=dim_keys[col] | button_keys[col];
        fm1_led_mid[col]=button_keys[col];
    }
}

uint32_t board_ticks(void) { return fm1_ticks(); }
uint32_t board_pending(void) { return fm1_audio_pending(); }
void board_ack_aux(uint32_t pending) { fm1_audio_ack_aux((uint8_t)pending); }
unsigned board_free_half(void) { return fm1_audio_free_half(); }
void board_ack_half(void) { fm1_audio_ack_half(); }
void board_disable_output(void) { fm1_audio_stop(); }
uint32_t board_lock(void) { return fm1__lock(); }
void board_unlock(uint32_t previous) { fm1__unlock(previous); }

void fm1_timer5_irq(void) { fm1_timer5_ack(); fm1_input_tick(); }
static void fm1_fault(const fm1_crash_t *crash)
{
    (void)crash;
    fm1_audio_stop();
    for (;;) {} /* watchdog resets the board */
}
void *memcpy(void *dest, const void *source, unsigned bytes)
{
    uint8_t *out=dest;
    const uint8_t *in=source;
    while (bytes--) *out++=*in++;
    return dest;
}
void *memset(void *dest, int value, unsigned bytes)
{
    uint8_t *out=dest;
    while (bytes--) *out++=(uint8_t)value;
    return dest;
}

static void mark_supervisor_stack(void)
{
    const volatile uint32_t *probe=_sstack_lo;
    while(probe<_sstack_top && *probe==STACK_PATTERN) ++probe;
    compas_supervisor_watermark=(uint32_t)((uintptr_t)_sstack_top-(uintptr_t)probe);
}

#ifdef COMPAS_EMU_STRESS
/* Separate emulator-only image. The regular board always boots stopped. */
static void emu_load(void)
{
    static uint32_t last, next;
    static unsigned stage;
    const volatile BoardStats *stats=&board_stats;
    const uint32_t block=stats->callbacks;
    if(block<20 || block==last || block<next) return;
    last=block;
    if(stage==0) {
        board_submit((BoardCommand){BOARD_ASSIGN,0,15});
        board_submit((BoardCommand){BOARD_ASSIGN,1,14});
        board_submit((BoardCommand){BOARD_MASTER,100,0});
        board_submit((BoardCommand){CP_BPM,180,0});
        board_submit((BoardCommand){CP_FEEL,100,0});
        next=block+8;
    } else if(stage==1) {
        board_submit((BoardCommand){CP_START,0,0});
        next=block+24;
    } else if(stage==24) {
        board_submit((BoardCommand){BOARD_CUE,8,0});
        next=block+24;
    } else if(stage==44) {
        board_submit((BoardCommand){BOARD_GUIDE,0,0});
        board_submit((BoardCommand){BOARD_ENDING,0,0});
        next=block+24;
    } else if(stage==9) {
        board_submit((BoardCommand){CP_SECTION,1,0});
        next=block+24;
    } else {
        static const uint8_t sound[]={0,2,4,5,6,7,9,11};
        for(unsigned i=0;i<sizeof sound;++i)
            board_submit((BoardCommand){BOARD_RACK,sound[i],127});
        next=block+24;
    }
    ++stage;
}
#endif

#ifdef COMPAS_EMU_SWEEP
#include "sweep.inc"
#endif
#ifdef COMPAS_EMU_COMPOUND
#include "compound.inc"
#endif

#ifdef COMPAS_EMU_STORE
int store_read(uint32_t off, void *dest, unsigned size)
{
    return FL_FAR(fl_read_ram)(off,dest,size);
}
int store_erase(uint32_t off)
{
    uint32_t elapsed;
    fm1_wdt_feed();
    return FL_FAR(fl_erase4k_ram)(off,&elapsed);
}
int store_program(uint32_t off, const void *src, unsigned size)
{
    uint32_t elapsed;
    fm1_wdt_feed();
    return FL_FAR(fl_prog_ram)(off,src,size,&elapsed);
}

static void store_open(void)
{
#ifdef COMPAS_NO_SHOW_STORE
    /* 1.0 release: the BB1 layout puts the app area over 0x90000-0x93000, so
     * nothing is ever written there; the set list lives until power-off. */
    return;
#endif
#ifdef COMPAS_UNIT_STORE
    extern const uint32_t compas_unit_store_end;
    (void)*(const volatile uint32_t *)&compas_unit_store_end;   /* keep the layout marker linked */
    if(!COMPAS_JEDEC_OK(FL_FAR(fl_jedec_ram)())) return;
    store_enabled=1;
    store_boot();
    return;
#else
    const char *marker=STORE_MARKER;
    char readback[sizeof STORE_MARKER-1];
    if(!COMPAS_JEDEC_OK(FL_FAR(fl_jedec_ram)()) ||
       store_read(STORE_FIXTURE,readback,sizeof readback)) return;
    for(unsigned i=0;i<sizeof readback;++i)
        if(readback[i]!=marker[i]) return;
    store_enabled=1;
    store_boot();
#endif
}
#ifdef COMPAS_UNIT_STORE
/* Read by board-emu.py and the size gate: the app must end before this. */
__attribute__((used)) const uint32_t compas_unit_store_end=STORE_APP_END;
#endif

static UndoHold undo_gesture;
static uint8_t undo_wanted;

static void store_poll(void)
{
    if(!store_enabled || (!undo_wanted && !board_store_pending())) return;
    uint32_t irq=board_lock();
    const unsigned saving=board_store_pending();
    if(!saving && (!undo_wanted || board_view(0).fault || !board_ota_idle())) {
        /* A command is still queued, or the band plays: ask again. */
        const BoardView v=board_view(0);
        if(undo_wanted && (v.playing || v.fault)) {
            undo_wanted=0;
            board_store_result(CP_STOP_FIRST);
        }
        board_unlock(irq);
        return;
    }
    /* NOR temporarily takes XIP offline. Quiesce DMA before touching it. */
    fm1_audio_stop();
    fm1_audio_ack_half();
    if(saving) board_store_result(store_commit());
    else {
        const BoardView before=board_view(0);
        undo_wanted=0;
        const unsigned done=store_undo();
        if(done!=CP_RANGE) board_store_reopen(before.song,before.master);
        board_store_result(done);
    }
    for(unsigned half=0;half<2;++half)
        for(unsigned word=0;word<BOARD_WORDS;++word) board_dma[half][word]=0;
    fm1_audio_init(board_dma[0],BOARD_WORDS,isr_alnk0,3);
    board_unlock(irq);
}
#endif

#ifdef COMPAS_USB
#include "usb/runtime.inc"
#include "editor.inc"
#include "sideman.h"

/* Compás 1.2: Sideman state reports, MIDI clock out and Start/Stop in.
 * Runs every 0.5 ms with USB in the foreground; nothing here touches audio. */
static Sideman sideman;
static MidiClock midiclock;
static uint8_t midi_knob=SIDEMAN_KNOB_NONE;
static uint32_t midi_last;
/* encoder index (SELECT, ALGORITHM, K1..K4, PRESETS) to the Sideman knob code */
static inline uint8_t midi_knob_of(unsigned enc) { return (uint8_t)(enc<2u?enc+4u:enc<6u?enc-2u:6u); }

static void compas_midi_service(uint32_t now)
{
    if(now-midi_last<12000u) return;
    midi_last=now;
    if(!usb.config) { midiclock.playing=0; sideman.primed=0; usb.rt_in=0; usb_rt_clear(&realtime_out);return; }
    if(usb.rt_in) {
        unsigned start=usb.rt_in==1u;
        usb.rt_in=0;
        panel_remote(&panel,start);
    }
    const BoardView v=board_view(panel.page==PANEL_BASS?BOARD_BASS_LINE_ROLE:panel.role);
    const unsigned bpm=board_effective_bpm(v);
    const ClockOut c=midiclock_step(&midiclock,v.playing,v.position,cp_quarter_bpm(bpm),now);
    if(c.stop) usb_midi_realtime(CLOCK_STOP);
    if(c.start) usb_midi_realtime(CLOCK_START);
    for(unsigned i=0;i<c.ticks;++i) usb_midi_realtime(CLOCK_TICK);
    SidemanState st={panel.page,panel.role,panel_lang,midi_knob,(uint16_t)bpm,
                     v.study,v.playing,v.part,0,0,0};
#ifdef COMPAS_HANAN
    st.hanan=board_kumbia_pattern(v);
    st.kumbia=v.hanan_mode;
#endif
    uint8_t report[SIDEMAN_BYTES];
    if(sideman_due(&sideman,&st,now,report) && ota_wire_send(report,SIDEMAN_BYTES)==0)
        sideman_sent(&sideman,&st,now);
}

/* Spell out the store: the PI32 compiler can emit a stride of eight for
 * the paired pointer increments in this copy loop. */
static __attribute__((noinline)) void usb_load_ram_code(void)
{
    const uint32_t *source=_rt_load;
    for(uint32_t *dest=_rt_start;dest<_rt_end;++dest) {
        uint32_t word=*source++;
        __asm__ volatile("[%0] = %1" :: "r"(dest), "r"(word) : "memory");
    }
}
#endif

/* Check only at startup, with audio and LCD still inactive. */
static unsigned recovery_chord_held(void)
{
    const uint32_t chord=(1u<<FM1_BTN_OCT_DOWN)|(1u<<FM1_BTN_OCT_UP);
    for(unsigned frame=0;frame<FM1_DEB_PRESS+2;++frame)
        fm1_input_scan();
    const uint32_t pressed=fm1_in.buttons;
#ifdef COMPAS_USB
    const uint32_t rom_chord=chord|(1u<<PANEL_PLAY_BUTTON);
    if((pressed!=chord && pressed!=rom_chord) || fm1_in.notes) return 0;
#else
    if(pressed!=chord || fm1_in.notes) return 0;
#endif

    const uint32_t start=fm1_ticks();
    do {
        fm1_input_scan();
        if(fm1_in.buttons!=pressed || fm1_in.notes) return 0;
    } while(fm1_ticks()-start<6000000u); /* 250 ms at 24 MHz */
    return pressed==chord ? 1u : 2u;
}

#ifndef COMPAS_LANG_DEFAULT
#define COMPAS_LANG_DEFAULT 0
#endif

void fm1_cstart(void)
{
    uint32_t *dest;
    const uint32_t *source;
    for(dest=_bss_start; dest<_bss_end; ++dest) *dest=0;
    for(dest=_pool_start; dest<_pool_end; ++dest) *dest=0;
    for(dest=_data_start,source=_data_load; dest<_data_end; ++dest) *dest=*source++;
    for(volatile uint32_t *mark=_sstack_lo;mark<_sstack_top;++mark) *mark=STACK_PATTERN;

    fm1_time_init();
    fm1_reset_reason();
    fm1_wdt_arm(0x0D);
#ifdef COMPAS_USB
    unsigned safe=recovery_usb_begin(&recovery_guard,fm1_boot.p3_rst&4u);
    fm1_input_init();
    unsigned chord=recovery_chord_held();
    if(chord==2) compas_enter_rom();
    fm1_irq_init();
    lcd_init();
    usb_load_ram_code();
    usb_flash_ok=usb_supported_flash();
    if(usb_flash_ok) (void)ota_boot_cleanup(); /* before safe mode too, as BB1 does */
    if(safe || chord) {
        fm1_irq_enable_all();
        compas_usb_safe();
    }
#else
    if(recovery_begin(&recovery_guard,fm1_boot.p3_rst&4u))
        fm1_enter_uboot();
    fm1_input_init();
    if(recovery_chord_held()) {
        recovery_healthy(&recovery_guard);
        fm1_enter_uboot();
    }
    fm1_irq_init();
    lcd_init();
#endif
    board_init();
#ifdef COMPAS_USB
    compas_editor_init();
#endif
    panel_lang=COMPAS_LANG_DEFAULT;
    fm1_adc_init();
    (void)fm1_adc_read(FM1_ADC_MASTER);
#ifdef COMPAS_EMU_STORE
    for(dest=_rt_start,source=_rt_load; dest<_rt_end; ++dest) *dest=*source++;
    store_open();
#endif
    /* Storage restore resets the audio owner; apply the physical boot level afterward. */
    panel_master(&panel,fm1_adc_read(FM1_ADC_MASTER));
    fm1_audio_init(board_dma[0],BOARD_WORDS,isr_alnk0,3);
    fm1_timer5_start(isr_timer5,4);
    FM1_T5_PRD=1200u; /* 6 MHz / 1200 = 5 kHz, 454 matrix frames/s. */
    fm1_irq_enable_all();
    board_submit((BoardCommand){BOARD_CUE,0,0});
    splash();
    const uint32_t splash_started=fm1_ticks();
    uint32_t last_frame=splash_started, last_master=splash_started;
    unsigned opening=1, previous_song=SET_SLOTS, rapid=0;
    for (;;) {
        fm1_wdt_feed();
#ifdef COMPAS_USB
        compas_usb_poll();
        compas_editor_tick(ota_now_ms(),usb.config);
        compas_editor_service();
        ota_service();
        compas_midi_service(fm1_ticks());
        if(usb.uboot_req) {
            fm1_audio_stop();
            compas_enter_rom();
        }
        if(usb.ota_req) {
            usb.ota_req=0;
            if(usb_flash_ok && board_ota_idle()) {
                fm1_audio_stop();
                fm1_audio_ack_half();
                ota_session();
                for(unsigned half=0;half<2;++half)
                    for(unsigned word=0;word<BOARD_WORDS;++word) board_dma[half][word]=0;
                fm1_audio_init(board_dma[0],BOARD_WORDS,isr_alnk0,3);
                model.panel.page=255;
                jobs=0;
            }
        }
#endif
#ifdef COMPAS_EMU_STORE
#ifdef COMPAS_USB
        /* Finish the frame already on the wire before an XIP-stalling save. */
        if(!jobs || measurement!=3)
#endif
            store_poll();
#endif
#ifdef COMPAS_EMU_STRESS
        emu_load();
#endif
#ifdef COMPAS_EMU_SWEEP
        emu_sweep();
#endif
#ifdef COMPAS_EMU_COMPOUND
        emu_compound();
#endif
        /* TIMER5 owns the matrix scan even while a screen stripe transfers. */
        int32_t enc[7];
        const uint32_t buttons=fm1_input_edges(0), keys=fm1_in.notes;
        unsigned activity=(buttons|(keys&~panel.held))!=0;
        for(unsigned i=0;i<7;++i) {
            enc[i]=fm1_enc_take(i);
            if(enc[i]) activity=1;
#ifdef COMPAS_USB
            if(enc[i]) midi_knob=midi_knob_of(i);
#endif
        }
        const uint32_t now=fm1_ticks();
        if(recovery_guard.pending && now-splash_started>=720000000u)
            recovery_healthy(&recovery_guard);
#ifdef COMPAS_EMU_STORE
        if(undo_hold(&undo_gesture,panel.page==PANEL_SET,buttons&(1u<<PANEL_GLO_BUTTON),
                     fm1_in.buttons==(1u<<PANEL_GLO_BUTTON) && !fm1_in.notes,now)) undo_wanted=1;
#endif
        panel_scan(&panel,buttons,keys,enc,now);
        update_key_lights(now,rapid);
        if(now-last_master>=480000u) {
            last_master=now;
            panel_master(&panel,fm1_adc_read(FM1_ADC_MASTER));
        }
        if(activity) stage_touch(now); /* boot-triggering commands also cross the audio mailbox */
        if((opening && activity) || now-last_frame>=120000u) {
            last_frame=now;
            const BoardView v=board_view(panel.page==PANEL_BASS?BOARD_BASS_LINE_ROLE:panel.role);
            if(opening && !activity && !v.fault && now-splash_started<15600000u) continue;
            if(v.song!=previous_song) {
                previous_song=v.song;
                cameo_active=v.song<SET_SLOTS;
                cameo_started=now;
            }
            if(v.fault || now-cameo_started>=21600000u) cameo_active=0;
            PanelKeys keys_for_screen=panel_keys(&panel,v);
            update_key_map(keys_for_screen);
            rapid=v.next_bar;
            stage_offer(&panel,v,keys_for_screen,board_rack_feedback(),opening,cameo_active && !v.result,now);
            opening=0;
            mark_supervisor_stack();
        }
        /* A beat has a bounded set of small regions. Finish that set in
         * one pass so a new decorative offer cannot restart its strips. */
        const unsigned paint_kind=measurement;
        uint32_t paint_started=fm1_ticks();
        unsigned stripes=0;
        do {
            stage_work();++stripes;
#ifdef COMPAS_USB
            /* Keep clock/telemetry service at one-stripe intervals even
             * when the input/MASTER pass batches full-frame stripes. */
            if(paint_kind==3 && measurement==3 && jobs && stripes<
#ifdef COMPAS_CPS7
               4u
#else
               2u
#endif
               ) {
                compas_usb_poll();compas_midi_service(fm1_ticks());
            }
#endif
        } while(jobs && ((paint_kind==1 && measurement==1) ||
                 (paint_kind==3 && measurement==3 &&
#ifdef COMPAS_CPS7
                  /* Short end-of-region stripes can share a pass. The
                   * elapsed cap, not four full stripes, bounds the batch. */
                  stripes<4u && fm1_ticks()-paint_started<240000u
#else
                  stripes<2u && fm1_ticks()-paint_started<240000u
#endif
                  )));
        uint32_t paint_ticks=fm1_ticks()-paint_started;
        if(compas_foreground_paint_ticks<paint_ticks) compas_foreground_paint_ticks=paint_ticks;
    }
}
