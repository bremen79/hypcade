/*
 * ____ DAPHNE COPYRIGHT NOTICE ____
 *
 * Copyright (C) 2001-2007 Mark Broadhead, 2024 DirtBagXon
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

const RomSet laireuro_roms{"laireuro", {
    {"program", {
        {"elu45.bin", nullptr, 0x0000, 0x2000, 0x4D3A9EAC},
        {"elu46.bin", nullptr, 0x2000, 0x2000, 0x8479612B},
        {"elu47.bin", nullptr, 0x4000, 0x2000, 0x6a66f6b4},
        {"elu48.bin", nullptr, 0x6000, 0x2000, 0x36575106},
    }},
    {"characters", {
        {"elu33.bin", nullptr, 0x0000, 0x2000, 0xe7506d96},
    }},
}};

const RomSet aceeuro_roms{"aceeuro", {
    {"program", {
        {"sa_u45a.bin", nullptr, 0x0000, 0x2000, 0x41264d46},
        {"sa_u46a.bin", nullptr, 0x2000, 0x2000, 0xbc1c70cf},
        {"sa_u47a.bin", nullptr, 0x4000, 0x2000, 0xff3f77c7},
        {"sa_u48a.bin", nullptr, 0x6000, 0x2000, 0x8c83ac81},
        {"sa_u49a.bin", nullptr, 0x8000, 0x2000, 0x03b58fc3},
    }},
    {"characters", {
        {"sa_u33a.bin", nullptr, 0x0000, 0x2000, 0xa8c14612},
    }},
}};

const RomSet lair_ita_roms{"lair_ita", {
    {"program", {
        {"lair_ita_45.bin", nullptr, 0x0000, 0x2000, 0x2ed85958},
        {"elu46.bin", "laireuro", 0x2000, 0x2000, 0x8479612b},
        {"elu47.bin", "laireuro", 0x4000, 0x2000, 0x6a66f6b4},
        {"lair_ita_48.bin", nullptr, 0x6000, 0x2000, 0x0c0b3011},
    }},
    {"characters", {
        {"elu33.bin", "laireuro", 0x0000, 0x2000, 0xe7506d96},
    }},
}};

const RomSet lair_d2_roms{"lair_d2", {
    {"program", {
        {"elu45_d2.bin", nullptr, 0x0000, 0x2000, 0x329b354a},
        {"elu46.bin", "laireuro", 0x2000, 0x2000, 0x8479612B},
        {"elu47.bin", "laireuro", 0x4000, 0x2000, 0x6a66f6b4},
        {"elu48.bin", "laireuro", 0x6000, 0x2000, 0x36575106},
    }},
    {"characters", {
        {"elu33.bin", "laireuro", 0x0000, 0x2000, 0xe7506d96},
    }},
}};
