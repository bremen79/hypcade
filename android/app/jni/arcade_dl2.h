// Hypcade: Copyright (C) 2026 Francesco Orabona.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "arcade_signature.h"
#include <array>
#include <cstring>

// Upstream-supported DL2 revisions. A zero gate means ROM-derived overlay
// text, because that revision has no native gameplay prompt routine. Addresses
// come from each ROM's move loader and prompt branch, not translated US RAM.
struct Dl2Profile {
    const char *game;
    int version;
    uint32_t crc;
    unsigned player, records, table, frame, opens, closes, gate, count;
    unsigned items;
};

// One instance across translation units, including on C++11 builds.
inline const std::array<Dl2Profile, 9> &dl2_profiles() {
    static const std::array<Dl2Profile, 9> profiles = {{
        {"lair2_211",1,0x9f2660a3U,0x4cb8,0x4ca2,0x5214,0x9564,0x956c,0x9566,0,1192,0x961e},
        {"lair2_300",2,0xdec4f2e3U,0x4bb6,0x4ba0,0x4eca,0x9434,0x943c,0x9436,0,1194,0x94ee},
        {"lair2_314",3,0xaf92b612U,0x50e2,0x50cc,0x53b4,0x9a44,0x9a4c,0x9a46,0,1200,0x9afe},
        {"lair2_315",0,0x13ec0600U,0x50ee,0x50d8,0x53c0,0x9a44,0x9a4c,0x9a46,0,1200,0x9afe},
        {"lair2_316_euro",7,0xd68f1b13U,0x5086,0x5070,0x536a,0x9a36,0x9a3e,0x9a38,0,1200,0x9aee},
        {"lair2_318",5,0x64706492U,0x54b2,0x549c,0x57b2,0x9ef8,0x9f00,0x9efa,0,1200,0x9fb2},
        {"lair2",6,0xe9453a1bU,0x56aa,0x5694,0x5a24,0xa158,0xa160,0xa15a,0x27f9,1200,0xa27a},
        {"lair2_319_euro",8,0xcc23ad9fU,0x5392,0x537c,0x570c,0x9e48,0x9e50,0x9e4a,0x24f1,1200,0x9f68},
        {"lair2_319_span",9,0x4b9a811dU,0x564e,0x5638,0x59ce,0xa168,0xa170,0xa16a,0x27ab,1200,0xa222},
    }};
    return profiles;
}

inline const Dl2Profile *dl2_profile(int version) {
    for (const auto &profile : dl2_profiles())
        if (profile.version == version) return &profile;
    return nullptr;
}

// Identify the original program before applying any session changes.
inline const Dl2Profile *verify_dl2_rom(const uint8_t *memory, size_t size,
                                       const char *game, int version) {
    const auto *profile = dl2_profile(version);
    if (!memory || size < 0x100000 || !game || !profile ||
        (std::strcmp(game, "lair2") && std::strcmp(game, profile->game)) ||
        arcade_rom_crc(memory + 0xf0000, 65536) != profile->crc) return nullptr;
    return profile;
}
