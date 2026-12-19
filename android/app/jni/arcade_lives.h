// Hypcade: Copyright (C) 2026 Francesco Orabona.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "arcade_dl2.h"
#include <cstdint>
#include <initializer_list>
#include <cstring>

// Apply once to the session's switches and verified program image.
// Zero selects unlimited retries, starting with three lives.
namespace arcade_lives {
inline void classic(uint8_t &a, uint8_t &b, bool originalAce, int lives) {
    // Enhanced Ace uses the Dragon's Lair layout.
    if (originalAce) {
        a = (a & ~2) | (lives == 5 ? 0 : 2);
        b = (b & ~0x20) | (lives ? 0x20 : 0);
    } else {
        a = (a & ~0x20) | (lives == 5 ? 0x20 : 0);
        b = (b & ~4) | (lives ? 0 : 4);
    }
}

inline void european(uint8_t &bank, const char *game, int lives) {
    // These boards invert the second bank before decoding the life count.
    if (!strcmp(game, "lair_ita"))
        bank = (bank & ~0x30) | (lives == 5 ? 0 : 0x20);
    else
        bank = (bank & ~0x40) | (lives == 5 ? 0 : 0x40);
}

// European Ace checks the program on startup. Leave it intact and ignore
// only a single-life decrement, preserving the high bits of each counter.
inline bool euroDeath(const char *game, uint16_t addr, uint8_t before, uint8_t after) {
    if (before != after + 1 || !(before & 63)) return false;
    if (addr == 0xa231 || addr == 0xa239) return !strcmp(game, "aceeuro");
    return (addr == 0xa149 || addr == 0xa14a) && strcmp(game, "aceeuro");
}

inline bool ace91(uint8_t *rom, int lives) {
    // Both revisions load the start and continue counts from operator settings.
    if (rom[0xa6e] != 0xa0 || rom[0xd90] != 0xa0 ||
        memcmp(rom + 0x882, "\xfe\x4c\x05\x74\x0e", 5)) return false;
    for (auto at : {0xa6e, 0xd90}) {
        rom[at] = 0xb0; // MOV AL, immediate
        rom[at+1] = lives ? lives : 3;
        rom[at+2] = 0x90;
    }
    if (!lives) memset(rom + 0x882, 0x90, 5); // DEC and its dependent JZ
    return true;
}

inline bool dl2(uint8_t *rom, const Dl2Profile *profile, int lives) {
    if (!profile) return false;
    const unsigned counter = profile->player + 2;
    // The nine revisions share indexed stores to the current player's
    // counter. Earlier ones use a literal 3, later ones load AX from EEPROM.
    const uint8_t count = lives ? lives : 3;
    unsigned starts = 0, losses = 0, continues = 0, checks = 0;
    auto loadCount = [rom, count](unsigned at) {
        rom[at] = 0xb8; // MOV AX, immediate
        rom[at+1] = count;
        rom[at+2] = 0;
    };
    for (unsigned i = 9; i < 0x4000; ++i) {
        if (rom[i+2] != (counter & 255) || rom[i+3] != (counter >> 8)) continue;
        if (rom[i] == 0xff && rom[i+1] == 0x8f) {
            if (!lives) memset(rom + i, 0x90, 4); // DEC word [BX+counter]
            ++losses;
        } else if (rom[i+1] == 0xa3 && rom[i-2] == 0xa3) {
            // The new-game path stores AX directly to both players.
            loadCount(i-5);
            ++starts;
        } else if ((rom[i] == 0xc7 || rom[i] == 0x83) && rom[i+4] == 3 &&
                   rom[i+1] == (rom[i] == 0xc7 ? 0x87 : 0xbf)) {
            // MOV or CMP against the literal continue count.
            rom[i+4] = count;
            if (rom[i] == 0xc7) ++continues; else ++checks;
        } else if ((rom[i] == 0x89 || rom[i] == 0x39) && rom[i+1] == 0x87 &&
                   (rom[i-9] == 0xa1 || rom[i-9] == 0xb8)) {
            loadCount(i-9);
            if (rom[i] == 0x89) ++continues; else ++checks;
        }
    }
    return starts == 1 && losses == 1 && continues >= 2 && checks == 1;
}
}
