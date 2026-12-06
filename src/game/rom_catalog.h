/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <initializer_list>

struct RomChip {
    const char *filename;
    const char *archive; // nullptr uses the ROM set's game ID
    unsigned offset;
    unsigned size;
    std::uint32_t crc;
};

struct RomGroup {
    const char *region;
    std::initializer_list<RomChip> chips;
};

struct RomSet {
    const char *id;
    std::initializer_list<RomGroup> groups;
};

struct RomVersion {
    const RomSet &set;
    bool supported; // explicit -version was recognized for this board
};

struct RomFamily {
    const RomSet &initial;
    RomVersion (*select)(const RomSet &current, int version);
};

// Negative version means the caller supplied no override. Strict lookup is
// used by the launcher when enabling revision-specific features.
const RomSet *find_rom_set(const char *id, int version, bool strict = false);

namespace roms {
extern const RomFamily astron, astronh, blazer, cobraab, galaxy, galaxyp;
extern const RomFamily badlands, badlandp;
extern const RomFamily bega, cobra, roadblaster;
extern const RomFamily cliff, cliffalt, cliffalt2, cliff_ox, gtg;
extern const RomFamily cobraconv, esh, gpworld, interstellar;
extern const RomFamily lair, lairalt, dle11, dle2, ace, sae;
extern const RomFamily laireuro, aceeuro, lair2, ace91;
extern const RomFamily mach3, cobram3, uvt;
extern const RomFamily superd, sdqshort, sdqshortalt, thayers;

struct Dl2Revision {
    int version;
    const RomSet &set;
    bool uses_philips_player;
};

const Dl2Revision &dl2_revision(int requested);
}
