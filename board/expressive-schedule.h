#ifndef COMPAS_EXPRESSIVE_SCHEDULE_H
#define COMPAS_EXPRESSIVE_SCHEDULE_H
#include <stdint.h>
/* At most current/next main+grace for each of 15 lanes. Phase is measured in
 * the engine's integer step-clock units, so tempo changes do not move a hit
 * onto a different fraction of the step. Equal-time hits retain voice order. */
enum { COMPAS_SCHEDULE_MAX=60 };
typedef struct { uint32_t due;uint8_t sound,gain,step,lookahead; } CompasScheduledHit;
typedef struct {
    CompasScheduledHit hits[COMPAS_SCHEDULE_MAX];
    uint8_t count,next;
} CompasSchedule;
static inline void compas_schedule_clear(CompasSchedule *s) { s->count=s->next=0; }
static inline int compas_schedule_add(CompasSchedule *s,int32_t due,uint32_t span,
                                    unsigned sound,unsigned gain,unsigned step,unsigned ahead)
{
    if(due<0 || (uint32_t)due>=span || !gain)return 1;
    if(s->count==COMPAS_SCHEDULE_MAX)return 0;
    unsigned at=s->count++;
    while(at && (s->hits[at-1].due>(uint32_t)due ||
          (s->hits[at-1].due==(uint32_t)due && s->hits[at-1].sound>sound))) {
        s->hits[at]=s->hits[at-1];--at;
    }
    s->hits[at]=(CompasScheduledHit){(uint32_t)due,(uint8_t)sound,(uint8_t)gain,(uint8_t)step,(uint8_t)ahead};
    return 1;
}
#endif
