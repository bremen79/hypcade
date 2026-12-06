/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
// SPDX-License-Identifier: GPL-3.0-or-later
#include "rom_catalog.h"

#include <cstring>

#ifdef _WIN32
#else
#include <strings.h>
#endif

namespace roms {
namespace {
#include "roms/astron.inc"
#include "roms/badlands.inc"
#include "roms/bega.inc"
#include "roms/cliff.inc"
#include "roms/cobraconv.inc"
#include "roms/esh.inc"
#include "roms/gpworld.inc"
#include "roms/interstellar.inc"
#include "roms/lair.inc"
#include "roms/lair2.inc"
#include "roms/laireuro.inc"
#include "roms/mach3.inc"
#include "roms/superd.inc"
#include "roms/thayers.inc"

RomVersion bega_revision(const RomSet &current, int version)
{
    switch (version) {
    case 1: return {current, true};
    case 2: return {begar1_roms, true};
    default: return {current, false};
    }
}

RomVersion esh_revision(const RomSet &current, int version)
{
    switch (version) {
    case 1: return {current, true};
    case 2: return {eshalt_roms, true};
    case 3: return {eshalt2_roms, true};
    case 4: return {eshfix7_roms, true};
    case 5: return {eshfix7alt_roms, true};
    case 6: return {eshfix7alt2_roms, true};
    default: return {current, false};
    }
}

RomVersion lair_revision(const RomSet &current, int version)
{
    switch (version) {
    case 1: return {current, true};
    case 2: return {&current == &lair_roms ? lair_f_roms : current, true};
    case 3: return {&current == &lair_roms ? lair_e_roms : current, true};
    default: return {current, false};
    }
}

RomVersion lairalt_revision(const RomSet &current, int version)
{
    switch (version) {
    case 1: return {current, true};
    case 2: return {lair_b_roms, true};
    case 3: return {lair_c_roms, true};
    case 4: return {lair_d_roms, true};
    case 5: return {lair_n1_roms, true};
    case 6: return {lair_x_roms, true};
    default: return {current, false};
    }
}

RomVersion dle11_revision(const RomSet &current, int version)
{
    return {current, version == 1};
}

RomVersion dle2_revision(const RomSet &current, int version)
{
    switch (version) {
    case 0: return {dle20_roms, true};
    case 1: return {current, true};
    default: return {current, false};
    }
}

RomVersion ace_revision(const RomSet &current, int version)
{
    switch (version) {
    case 1: return {current, true};
    case 2: return {ace_a2_roms, &current != &sae_roms};
    case 3: return {ace_a_roms, &current != &sae_roms};
    default: return {current, false};
    }
}

RomVersion laireuro_revision(const RomSet &current, int version)
{
    switch (version) {
    case 1: return {current, true};
    case 2: return {lair_ita_roms, &current != &aceeuro_roms};
    case 3: return {lair_d2_roms, &current != &aceeuro_roms};
    default: return {current, false};
    }
}

constexpr Dl2Revision dl2_default{6, lair2_roms, false};
constexpr Dl2Revision dl2_alternates[] = {
    {0, lair2_315_roms, false},
    {1, lair2_211_roms, false},
    {2, lair2_300_roms, false},
    {3, lair2_314_roms, false},
    // Version 4 was reserved for 3.17. The known image matches 3.19.
    {5, lair2_318_roms, false},
    {7, lair2_316_euro_roms, true},
    {8, lair2_319_euro_roms, true},
    {9, lair2_319_span_roms, false},
};

RomVersion select_dl2_roms(const RomSet &, int version)
{
    const auto &selected = dl2_revision(version);
    return {selected.set, selected.version == version};
}

RomVersion ace91_revision(const RomSet &current, int version)
{
    switch (version) {
    case 0: return {current, true};
    case 1: return {ace91_euro_roms, true};
    default: return {current, false};
    }
}

RomVersion thayers_revision(const RomSet &current, int version)
{
    switch (version) {
    case 1: return {current, true};
    case 2: return {tq_alt_roms, true};
    case 3: return {tq_swear_roms, true};
    default: return {current, false};
    }
}
}

const Dl2Revision &dl2_revision(int requested)
{
    for (const auto &revision : dl2_alternates) {
        if (revision.version == requested) return revision;
    }
    return dl2_default;
}

const RomFamily astron{astronp_roms, nullptr}, astronh{astron_roms, nullptr};
const RomFamily blazer{blazer_roms, nullptr}, cobraab{cobraab_roms, nullptr};
const RomFamily galaxy{galaxy_roms, nullptr}, galaxyp{galaxyp_roms, nullptr};
const RomFamily badlands{badlands_roms, nullptr}, badlandp{badlandp_roms, nullptr};
const RomFamily bega{bega_roms, bega_revision}, roadblaster{roadblaster_roms, bega_revision};
const RomFamily cobra{cobra_roms, nullptr}, cobraconv{cobraconv_roms, nullptr};
const RomFamily cliff{cliff_roms, nullptr}, cliffalt{cliffalt_roms, nullptr};
const RomFamily cliffalt2{cliffalt2_roms, nullptr}, cliff_ox{cliff_ox_roms, nullptr}, gtg{gtg_roms, nullptr};
const RomFamily esh{esh_roms, esh_revision};
const RomFamily gpworld{gpworld_roms, nullptr}, interstellar{interstellar_roms, nullptr};
const RomFamily lair{lair_roms, lair_revision}, lairalt{lair_a_roms, lairalt_revision};
const RomFamily dle11{dle11_roms, dle11_revision}, dle2{dle21_roms, dle2_revision};
const RomFamily ace{ace_roms, ace_revision}, sae{sae_roms, ace_revision};
const RomFamily laireuro{laireuro_roms, laireuro_revision}, aceeuro{aceeuro_roms, laireuro_revision};
const RomFamily lair2{dl2_default.set, select_dl2_roms}, ace91{ace91_roms, ace91_revision};
const RomFamily mach3{mach3_roms, nullptr}, cobram3{cobram3_roms, nullptr}, uvt{uvt_roms, nullptr};
const RomFamily superd{sdq_roms, nullptr}, sdqshort{sdqshort_roms, nullptr}, sdqshortalt{sdqshortalt_roms, nullptr};
const RomFamily thayers{tq_roms, thayers_revision};
}

const RomSet *find_rom_set(const char *id, int version, bool strict)
{
    static constexpr struct {
        const char *id;
        const RomFamily &family;
        int initial_version;
        bool check_name;
    } entries[] = {
#define ROM_DRIVER(name, driver, revision, check) {name, roms::driver, revision, check},
#define GAME_DRIVER(name, driver, revision, check)
#include "game_drivers.inc"
#undef GAME_DRIVER
#undef ROM_DRIVER
    };
    for (const auto &entry : entries) {
#ifdef _WIN32
        if (_stricmp(id, entry.id) != 0) continue;
#else
        if (strcasecmp(id, entry.id) != 0) continue;
#endif

        const auto &family = entry.family;
        const auto &initial = entry.initial_version < 0 ? family.initial
            : family.select(family.initial, entry.initial_version).set;
        // The launcher already recognizes lairalt as a name for Lair A.
        if (!strict && entry.check_name && std::strcmp(entry.id, initial.id) != 0) return nullptr;
        if (version < 0 || !family.select) return &initial;

        auto selected = family.select(initial, version);
        return strict && !selected.supported ? nullptr : &selected.set;
    }
    return nullptr;
}
