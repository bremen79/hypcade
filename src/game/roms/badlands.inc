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

const RomSet badlands_roms{"badlands", {
    {"program", {
        {"badlands.a13", nullptr, 0xC000, 0x2000, 0xA44776D6},
        {"badlands.a14", nullptr, 0xE000, 0x2000, 0x82CB4614},
    }},
    {"characters", {
        {"badlands.c8", nullptr, 0x0000, 0x2000, 0x590209FE},
    }},
    {"colors", {
        {"badlands.c4", nullptr, 0x0000, 0x20, 0x6757BE8D},
    }},
}};

const RomSet badlandp_roms{"badlandp", {
    {"program", {
        {"bl_hit_7a.bin", nullptr, 0xC000, 0x2000, 0xA135E444},
        {"bl_hit_6a.bin", nullptr, 0xE000, 0x2000, 0x4c287f37},
    }},
    {"characters", {
        {"bl_hit_9c.bin", nullptr, 0x0000, 0x2000, 0x44C3441E},
    }},
    {"colors", {
        {"bl_hit_4f.bin", nullptr, 0x0000, 0x20, 0x226f881},
    }},
}};
