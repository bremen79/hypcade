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

const RomSet bega_roms{"bega", {
    {"program", {
        {"an05-3", nullptr, 0x4000, 0x2000, 0xc917a283},
        {"an04-3", nullptr, 0x6000, 0x2000, 0x935b2b0a},
        {"an03-3", nullptr, 0x8000, 0x2000, 0x79438d80},
        {"an02-3", nullptr, 0xa000, 0x2000, 0x98ce4ca0},
        {"an01", nullptr, 0xc000, 0x2000, 0x15f8921d},
        {"an00-3", nullptr, 0xe000, 0x2000, 0x124a3a36},
    }},
    {"sound", {
        {"an06", nullptr, 0xe000, 0x2000, 0xcbbcd730},
    }},
    {"characters", {
        {"an0c", nullptr, 0x0000, 0x2000, 0x0c127207},
        {"an0b", nullptr, 0x2000, 0x2000, 0x09e4b780},
        {"an0a", nullptr, 0x4000, 0x2000, 0xe429305d},
    }},
    {"characters2", {
        {"an09", nullptr, 0x0000, 0x2000, 0xb7375fd7},
        {"an08", nullptr, 0x2000, 0x2000, 0xb5518391},
        {"an07", nullptr, 0x4000, 0x2000, 0x6b8ad735},
    }},
}};

const RomSet begar1_roms{"begar1", {
    {"program", {
        {"an05", nullptr, 0x4000, 0x2000, 0x91a05549},
        {"an04", nullptr, 0x6000, 0x2000, 0x670966fe},
        {"an03", nullptr, 0x8000, 0x2000, 0xd2d85cdf},
        {"an02", nullptr, 0xa000, 0x2000, 0x84d13c20},
        {"an01", "bega", 0xc000, 0x2000, 0x15f8921d},
        {"an00", nullptr, 0xe000, 0x2000, 0x184297f3},
    }},
    {"sound", {
        {"an06", "bega", 0xe000, 0x2000, 0xcbbcd730},
    }},
    {"characters", {
        {"an0c", "bega", 0x0000, 0x2000, 0x0c127207},
        {"an0b", "bega", 0x2000, 0x2000, 0x09e4b780},
        {"an0a", "bega", 0x4000, 0x2000, 0xe429305d},
    }},
    {"characters2", {
        {"an09", "bega", 0x0000, 0x2000, 0xb7375fd7},
        {"an08", "bega", 0x2000, 0x2000, 0xb5518391},
        {"an07", "bega", 0x4000, 0x2000, 0x6b8ad735},
    }},
}};

const RomSet cobra_roms{"cobra", {
    {"program", {
        {"au03-2", nullptr, 0x8000, 0x2000, 0x8f0a8fba},
        {"au02-2", nullptr, 0xa000, 0x2000, 0x7db11acf},
        {"au01-2", nullptr, 0xc000, 0x2000, 0x523dd8f6},
        {"au00-2", nullptr, 0xe000, 0x2000, 0x6c0f1f16},
    }},
    {"sound", {
        {"au06", nullptr, 0xe000, 0x2000, 0xccc94eb0},
    }},
    {"characters", {
        {"au0c", nullptr, 0x0000, 0x2000, 0xd00a2762},
        {"au0b", nullptr, 0x2000, 0x2000, 0x92247877},
        {"au0a", nullptr, 0x4000, 0x2000, 0x6aaedcf3},
    }},
    {"characters2", {
        {"au09", nullptr, 0x0000, 0x2000, 0x74e93394},
        {"au08", nullptr, 0x2000, 0x2000, 0x63158274},
        {"au07", nullptr, 0x4000, 0x2000, 0xd4bf12a5},
    }},
}};

const RomSet roadblaster_roms{"roadblaster", {
    {"program", {
        {"01.bin", nullptr, 0xc000, 0x2000, 0xe4733c49},
        {"00.bin", nullptr, 0xe000, 0x2000, 0x084d6ae2},
    }},
    {"sound", {
        {"02.bin", nullptr, 0xe000, 0x2000, 0x6c20335d},
    }},
    {"characters", {
        {"05-08.bin", nullptr, 0x0000, 0x2000, 0x4608b516},
        {"04-07.bin", nullptr, 0x2000, 0x2000, 0xda2c84d9},
        {"03-06.bin", nullptr, 0x4000, 0x2000, 0xd1ff5ffb},
    }},
    {"characters2", {
        {"05-08.bin", nullptr, 0x0000, 0x2000, 0x4608b516},
        {"04-07.bin", nullptr, 0x2000, 0x2000, 0xda2c84d9},
        {"03-06.bin", nullptr, 0x4000, 0x2000, 0xd1ff5ffb},
    }},
}};
