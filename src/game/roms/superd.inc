/*
 * ____ DAPHNE COPYRIGHT NOTICE ____
 *
 * Copyright (C) 2001-2005 Mark Broadhead
 *
 * This file is part of DAPHNE, a laserdisc arcade game emulator
 *
 * DAPHNE is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * DAPHNE is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

const RomSet sdq_roms{"sdq", {
    {"program", {
        {"sdq-prog.bin", nullptr, 0x0000, 0x4000, 0x96B931E2},
    }},
    {"characters", {
        {"sdq-char.bin", nullptr, 0x0000, 0x2000, 0x5FB0E440},
    }},
    {"colors", {
        {"sdq-cprm.bin", nullptr, 0x0000, 0x20, 0x96701569},
    }},
}};

const RomSet sdqshort_roms{"sdqshort", {
    {"program", {
        {"sdq_c45.rom", nullptr, 0x0000, 0x4000, 0x0F4D4832},
    }},
    {"characters", {
        {"sdq-char.bin", "sdq", 0x0000, 0x2000, 0x5FB0E440},
    }},
    {"colors", {
        {"sdq-cprm.bin", "sdq", 0x0000, 0x20, 0x96701569},
    }},
}};

const RomSet sdqshortalt_roms{"sdqshortalt", {
    {"program", {
        {"sdq_c45alt.rom", nullptr, 0x0000, 0x4000, 0xB12CE1F8},
    }},
    {"characters", {
        {"sdq-char.bin", "sdq", 0x0000, 0x2000, 0x5FB0E440},
    }},
    {"colors", {
        {"sdq-cprm.bin", "sdq", 0x0000, 0x20, 0x96701569},
    }},
}};
