#include <assert.h>
#include <stdio.h>
#include "expressive-timing.h"

static void tightening_preserves_the_take(void)
{
    static const int offsets[] = {-48, -31, -1, 0, 1, 31, 48};
    for (unsigned i = 0; i < sizeof offsets / sizeof *offsets; ++i) {
        int source = offsets[i];
        assert(compas_timing_tighten(source, 0) == source);
        assert(compas_timing_tighten(source, 100) == 0);
        (void)compas_timing_tighten(source, 37);
        assert(offsets[i] == source); /* the stored performance is untouched */
    }
    assert(compas_timing_tighten(96, 0) == 48);
    assert(compas_timing_tighten(-96, 0) == -48);
    assert(compas_timing_tighten(40, 50) == 20);
    assert(compas_timing_tighten(-40, 50) == -20);
}

static void offsets_wrap_in_every_supported_bar(void)
{
    static const unsigned steps[] = {16, 24, 32, 48};
    for (unsigned i = 0; i < sizeof steps / sizeof *steps; ++i) {
        unsigned n = steps[i];
        CompasEventTime early = compas_timing_resolve(0, n, -1);
        CompasEventTime late = compas_timing_resolve(n - 1u, n, 48);
        assert(early.step == n - 1u && early.phase == 95u);
        assert(late.step == n - 1u && late.phase == 48u);
        CompasEventTime next = compas_timing_resolve(n, n, 1);
        assert(next.step == 0 && next.phase == 1);
    }
    CompasEventTime none = compas_timing_resolve(7, 0, 12);
    assert(none.step == 0 && none.phase == 0);
}

static void flams_remain_grace_strokes(void)
{
    /* 44.1/48 kHz and straight/compound-meter step sizes. */
    assert(compas_flam_gap_frames(48000, 6000, 20) == 960);
    assert(compas_flam_gap_frames(44100, 5512, 20) == 882);
    assert(compas_flam_gap_frames(48000, 800, 30) == 200); /* quarter-step cap */
    assert(compas_flam_gap_frames(48000, 6000, 1) == 192); /* 4 ms floor */
    assert(compas_flam_gap_frames(48000, 6000, 80) == 1440); /* 30 ms ceiling */
    assert(compas_flam_gap_frames(0, 6000, 20) == 0);
    assert(compas_flam_gap_frames(48000, 0, 20) == 0);
    assert(compas_flam_grace_gain(100, 55) == 55);
    assert(compas_flam_grace_gain(127, 150) == 127);
}

int main(void)
{
    tightening_preserves_the_take();
    offsets_wrap_in_every_supported_bar();
    flams_remain_grace_strokes();
    puts("expressive timing ok");
    return 0;
}
