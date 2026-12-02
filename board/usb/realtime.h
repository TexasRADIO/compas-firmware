/* Compás transport is independent of the finite SysEx queue. MIDI realtime
 * may legally interrupt SysEx. Bound delayed clocks; never lose final Stop. */
#ifndef COMPAS_USB_REALTIME_H
#define COMPAS_USB_REALTIME_H
#include <stdint.h>
typedef struct { uint8_t stop,start,ticks; } UsbRealtime;
static inline void usb_rt_clear(UsbRealtime *q) { q->stop=q->start=q->ticks=0; }
static inline int usb_rt_put(UsbRealtime *q,uint8_t byte)
{
    if(byte==0xFC) {q->stop=1;q->start=q->ticks=0;return 0;}
    if(byte==0xFA) {q->start=1;q->ticks=0;return 0;}
    if(byte==0xF8 && q->ticks<4) {++q->ticks;return 0;}
    return -1;
}
static inline unsigned usb_rt_pending(const UsbRealtime *q)
{ return q->stop || q->start || q->ticks; }
static inline uint8_t usb_rt_take(UsbRealtime *q)
{
    if(q->stop) {q->stop=0;return 0xFC;}
    if(q->start) {q->start=0;return 0xFA;}
    if(q->ticks) {--q->ticks;return 0xF8;}
    return 0;
}
#endif
