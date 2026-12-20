/* Hypcade: Copyright (C) 2026 Francesco Orabona.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Single-machine, sequential Z80 replays. Keep the vendor commands and replace
 * the mechanical search and frame clocks with the 1x branch of ldp::pre_think.
 */
#include <stdint.h>
#include <stdlib.h>
#define ldp_update mechanical_update
#define ldp_play mechanical_play
#define ldp_set_speed mechanical_speed
#define ldp_init mechanical_init
#include "vendor/src/ldp/ldp.c"
#undef ldp_init
#undef ldp_play
#undef ldp_set_speed
#undef ldp_update

static uint64_t cycles, first_ms;
static unsigned hz, fpks, offset;

void ldp_init(Ldp *p, double fps, int frame) {
    cycles = first_ms = offset = 0;
    hz = fps == 25 ? 3579545 : 4000000;
    fpks = fps == 25 ? 25000 : 23976;
    mechanical_init(p, fpks / 1000.0, frame);
}

void ldp_play(Ldp *p) {
    if (p->state != LDP_PLAYING && p->state != LDP_SEARCHING) {
        // The next 59.94 Hz field starts elapsed playback millisecond one.
        uint64_t ms = cycles * 1000 / hz;
        uint64_t field = ((ms + 1) * 59940 + 999999) / 1000000;
        first_ms = field * 1000000 / 59940;
        offset = 0;
    }
    mechanical_play(p);
}

void ldp_set_speed(Ldp *p, double speed) {
    ldp_play(p);
    mechanical_speed(p, speed);
}

void ldp_update(Ldp *p, double seconds) {
    uint64_t previous = cycles * 1000 / hz;
    cycles += (uint64_t)(seconds * hz + 0.5);
    uint64_t ms = cycles * 1000 / hz;
    if (ms == previous) return;
    if (p->state == LDP_SEARCHING) {
        p->frame = p->search_target;
        p->state = LDP_PAUSED;
        p->search_clock = 0;
    } else if (p->state == LDP_PLAYING && ms >= first_ms) {
        if (p->speed != 1) abort();
        uint64_t elapsed = ms - first_ms + 1;
        while (elapsed >= (offset + 1ULL) * 1000000 / fpks) {
            ++offset;
            ++p->frame;
        }
        p->frame_clock = (double)elapsed / 1000;
    }
}
