#ifndef COMPAS_EXPRESSIVE_TIMING_H
#define COMPAS_EXPRESSIVE_TIMING_H

#include <stdint.h>

/*
 * Expressive timing is represented independently from the sequencer grid.
 * One step is 96 internal timing units, independently of MIDI resolution:
 * a sixteenth is one step and therefore 6 MIDI clocks at 24 PPQN. These
 * internal units do not increase the number of transmitted MIDI clocks.
 * The stored offset is
 * deliberately bounded to half a step so an event cannot cross more than one
 * neighbouring grid line.
 *
 * These helpers are pure integer arithmetic.  They do not alter a take, draw
 * a screen, allocate memory or run in the audio interrupt until a caller
 * explicitly adopts them.
 */
enum {
    COMPAS_TIMING_UNITS_PER_STEP = 96,
    COMPAS_TIMING_OFFSET_MIN = -48,
    COMPAS_TIMING_OFFSET_MAX = 48,
    COMPAS_FLAM_GAP_MIN_MS = 4,
    COMPAS_FLAM_GAP_MAX_MS = 30
};

typedef struct {
    uint8_t step;
    uint8_t phase;
} CompasEventTime;

static inline int compas_timing_clamp_offset(int offset)
{
    if (offset < COMPAS_TIMING_OFFSET_MIN) return COMPAS_TIMING_OFFSET_MIN;
    if (offset > COMPAS_TIMING_OFFSET_MAX) return COMPAS_TIMING_OFFSET_MAX;
    return offset;
}

/* amount=0 preserves the take; amount=100 places it on the grid. */
static inline int compas_timing_tighten(int played_offset, unsigned amount)
{
    int offset = compas_timing_clamp_offset(played_offset);
    if (amount >= 100u) return 0;
    int scaled = offset * (int)(100u - amount);
    return scaled < 0 ? -((-scaled + 50) / 100) : (scaled + 50) / 100;
}

/* Resolve an offset into a wrapped step plus a positive phase within it. */
static inline CompasEventTime compas_timing_resolve(unsigned step,
                                                    unsigned step_count,
                                                    int offset)
{
    CompasEventTime out = {0, 0};
    if (!step_count) return out;
    int span = (int)step_count * COMPAS_TIMING_UNITS_PER_STEP;
    int absolute = (int)(step % step_count) * COMPAS_TIMING_UNITS_PER_STEP +
                   compas_timing_clamp_offset(offset);
    absolute %= span;
    if (absolute < 0) absolute += span;
    out.step = (uint8_t)(absolute / COMPAS_TIMING_UNITS_PER_STEP);
    out.phase = (uint8_t)(absolute % COMPAS_TIMING_UNITS_PER_STEP);
    return out;
}

/*
 * Convert an explicit flam gap to frames.  The gap is restricted to 4-30 ms
 * and never exceeds a quarter of the current step, so it remains a grace
 * stroke at fast tempi and in compound meter.  A zero sample rate or step
 * disables the delayed stroke.
 */
static inline unsigned compas_flam_gap_frames(unsigned sample_rate,
                                              unsigned step_frames,
                                              unsigned gap_ms)
{
    if (!sample_rate || !step_frames) return 0;
    if (gap_ms < COMPAS_FLAM_GAP_MIN_MS) gap_ms = COMPAS_FLAM_GAP_MIN_MS;
    if (gap_ms > COMPAS_FLAM_GAP_MAX_MS) gap_ms = COMPAS_FLAM_GAP_MAX_MS;
    unsigned frames = (sample_rate * gap_ms + 500u) / 1000u;
    unsigned limit = step_frames / 4u;
    if (!limit) limit = 1;
    if (frames > limit) frames = limit;
    return frames ? frames : 1u;
}

static inline unsigned compas_flam_grace_gain(unsigned main_gain,
                                              unsigned percent)
{
    if (percent > 100u) percent = 100u;
    return (main_gain * percent + 50u) / 100u;
}

#endif
