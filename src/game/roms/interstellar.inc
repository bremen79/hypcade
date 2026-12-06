/*
 * ____ DAPHNE COPYRIGHT NOTICE ____
 *
 * Copyright (C) 2002-2005 Mark Broadhead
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

const RomSet interstellar_roms{"interstellar", {
    {"program", {
        {"rom2.top", nullptr, 0x0000, 0x2000, 0x5d643381},
        {"rom3.top", nullptr, 0x2000, 0x2000, 0xce5a2b09},
        {"rom4.top", nullptr, 0x4000, 0x2000, 0x7c2cb1f1},
        {"rom5.top", nullptr, 0x6000, 0x2000, 0x354377f6},
        {"rom6.top", nullptr, 0x8000, 0x2000, 0x0319bf40},
    }},
    {"sound", {
        {"rom1.top", nullptr, 0x0000, 0x2000, 0x4f34fb1d},
    }},
    {"speech", {
        {"rom11.bot", nullptr, 0x0000, 0x2000, 0x165cbc57},
    }},
    {"characters", {
        {"rom7.bot", nullptr, 0x0000, 0x2000, 0x1447ce3a},
        {"rom8.bot", nullptr, 0x2000, 0x2000, 0xe9c9e490},
        {"rom9.bot", nullptr, 0x4000, 0x2000, 0x9d79acb6},
    }},
    {"colors", {
        {"red6b.bot", nullptr, 0x000, 0x100, 0x5c52f844},
        {"green6c.bot", nullptr, 0x100, 0x100, 0x7d8c845c},
        {"blue6d.bot", nullptr, 0x200, 0x100, 0x5ebb81f9},
    }},
}};
