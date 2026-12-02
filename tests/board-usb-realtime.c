#include <assert.h>
#include "usb/realtime.h"
int main(void)
{
    UsbRealtime q={0};
    assert(!usb_rt_put(&q,0xFA));
    for(unsigned i=0;i<10000;++i)usb_rt_put(&q,0xF8);
    assert(usb_rt_take(&q)==0xFA);
    for(unsigned i=0;i<4;++i)assert(usb_rt_take(&q)==0xF8);
    assert(!usb_rt_pending(&q));
    usb_rt_put(&q,0xFA);usb_rt_put(&q,0xF8);usb_rt_put(&q,0xFC);
    assert(usb_rt_take(&q)==0xFC && !usb_rt_pending(&q));
    usb_rt_put(&q,0xFC);usb_rt_put(&q,0xFA);usb_rt_put(&q,0xF8);
    assert(usb_rt_take(&q)==0xFC && usb_rt_take(&q)==0xFA && usb_rt_take(&q)==0xF8);
    usb_rt_put(&q,0xFA);usb_rt_clear(&q);assert(!usb_rt_pending(&q));
    assert(usb_rt_put(&q,0x90)==-1);
    return 0;
}
