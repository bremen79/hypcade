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

const RomSet gpworld_roms{"gpworld", {
    {"program", {
        {"gpw_6162a.bin", nullptr, 0x0000, 0x4000, 0},
        {"gpw_6163.bin", nullptr, 0x4000, 0x4000, 0},
        {"gpw_6164.bin", nullptr, 0x8000, 0x4000, 0},
    }},
    {"characters", {
        {"gpw_6148.bin", nullptr, 0x0000, 0x1000, 0},
    }},
    {"sprites", {
        {"gpw_6149.bin", nullptr, 0x0000, 0x4000, 0},
        {"gpw_6150.bin", nullptr, 0x8000, 0x4000, 0},
        {"gpw_6151.bin", nullptr, 0x4000, 0x4000, 0},
        {"gpw_6152.bin", nullptr, 0xc000, 0x4000, 0},
        {"gpw_6153.bin", nullptr, 0x10000, 0x4000, 0},
        {"gpw_6154.bin", nullptr, 0x18000, 0x4000, 0},
        {"gpw_6155.bin", nullptr, 0x14000, 0x4000, 0},
        {"gpw_6156.bin", nullptr, 0x1c000, 0x4000, 0},
        {"gpw_6157.bin", nullptr, 0x20000, 0x4000, 0},
        {"gpw_6158.bin", nullptr, 0x28000, 0x4000, 0},
    }},
    {"misc", {
        {"gpw_6146.bin", nullptr, 0x000, 0x20, 0},
        {"gpw_6147.bin", nullptr, 0x020, 0x100, 0},
        {"gpw_5501.bin", nullptr, 0x120, 0x100, 0},
    }},
}};
