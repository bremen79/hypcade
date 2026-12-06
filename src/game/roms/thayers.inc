/*
 * ____ DAPHNE COPYRIGHT NOTICE ____
 *
 * Copyright (C) 2001 Mark Broadhead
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

const RomSet tq_roms{"tq", {
    {"program", {
        {"tq_u33.bin", nullptr, 0x0000, 0x8000, 0x82df5d89},
        {"tq_u1.bin", nullptr, 0xc000, 0x2000, 0xe8e7f566},
    }},
    {"cop", {
        {"tq_cop.bin", nullptr, 0x0000, 0x0400, 0x6748e6b3},
    }},
}};

const RomSet tq_alt_roms{"tq_alt", {
    {"program", {
        {"tq_u33.bin", "tq", 0x0000, 0x8000, 0x82df5d89},
        {"tq_u1.bin", nullptr, 0xc000, 0x2000, 0x33817e25},
    }},
    {"cop", {
        {"tq_cop.bin", "tq", 0x0000, 0x0400, 0x6748e6b3},
    }},
}};

const RomSet tq_swear_roms{"tq_swear", {
    {"program", {
        {"tq_u33_mod.bin", nullptr, 0x0000, 0x8000, 0x7be981df},
        {"tq_u1.bin", "tq", 0xc000, 0x2000, 0xe8e7f566},
    }},
    {"cop", {
        {"tq_cop.bin", "tq", 0x0000, 0x0400, 0x6748e6b3},
    }},
}};
