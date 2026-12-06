/*
* ____ DAPHNE COPYRIGHT NOTICE ____
*
* Copyright (C) 2003 Warren Ondras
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

const RomSet cobraconv_roms{"cobraconv", {
    {"program", {
        {"bd00", nullptr, 0xe000, 0x2000, 0x8d9ad777},
        {"bd01", nullptr, 0xc000, 0x2000, 0x1b4db507},
        {"bd02", nullptr, 0xa000, 0x2000, 0x3d802707},
        {"bd03", nullptr, 0x8000, 0x2000, 0xf1b9df77},
    }},
    {"sound", {
        {"bd07", nullptr, 0xe000, 0x2000, 0x584d714a},
    }},
    {"characters2", {
        {"bd06", nullptr, 0x0000, 0x2000, 0xb1340125},
        {"bd05", nullptr, 0x2000, 0x2000, 0x98412178},
        {"bd04", nullptr, 0x4000, 0x2000, 0x33013cc2},
    }},
    {"colors", {
        {"vd0-c.bpr", nullptr, 0x0000, 0x0020, 0x2c27aa0},
    }},
    {"misc", {
        {"vd0-t.bpr", nullptr, 0x0000, 0x0020, 0x78449942},
        {"lp4-2.pld", nullptr, 0x0100, 0x022A, 0x4bc65ab0},
    }},
}};
