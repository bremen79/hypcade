# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""DL2 3.19 bounds conditional on the video-less Sony/Philips polling model."""
from functools import lru_cache

TICK = 54945  # microseconds, rounded by the host driver


def first_tick(frame, phase, offset):
    """Invert floor(29.97 * elapsed_ms / 1000) with integer arithmetic."""
    ms = (frame * 100000 + 2996) // 2997
    return ((ms - offset) * 1000 - phase + TICK - 1) // TICK


def reported(tick, phase, offset):
    return ((phase + tick * TICK) // 1000 + offset) * 2997 // 100000


def sony_loss(windows, phase):
    # Play at tick + 4 ms. Relax each serial query independently to either
    # tick + 0 or + 1 ms. Each state transition needs a new reply.
    loss = 0
    ready = 1
    for opening, close, end in windows:
        tick = max(ready, first_tick(opening, phase, -3))
        loss += max(0, reported(tick, phase, -4) - opening)
        ready = max(first_tick(close, phase, -3) + 2, first_tick(end, phase, -3) + 1)
    return loss


def philips_loss(windows, phase, hints, extra):
    # Play at tick + 3 ms and query at tick + 7 ms. Text transfers
    # take an extra tick. Allow the initial status update either phase.
    def advance(tick, frame):
        delta = first_tick(frame, phase, 4) - tick
        return tick + 2 * max(0, (delta + 1) // 2)

    loss = 0
    tick = 1
    for index, (opening, close, end) in enumerate(windows):
        if index:
            # The previous end reply is already in RAM on entry. If it
            # opens this move, the ROM reads another reply before scoring.
            inside = reported(tick, phase, 4) >= opening
            tick += 2 + hints
        else:
            inside = False
        first = advance(tick, opening)
        loss += reported(first, phase, 4) - opening
        tick = first + (0 if inside and not hints else 2 + hints)
        if index == 0:
            tick += extra
        tick = advance(advance(tick, close) + 2, end)
    return loss


@lru_cache(maxsize=128)
def minimum_loss(windows, philips, hints):
    # gcd(54945,1000) = 5. Each seek may restart at its own best phase.
    phases = range(0, 1000, 5)
    if not philips:
        return min(sony_loss(windows, p) for p in phases)
    return min(philips_loss(windows, p, hints, extra)
               for p in phases for extra in range(1 + hints))
