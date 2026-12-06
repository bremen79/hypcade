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

const RomSet astronp_roms{"astronp", {
    {"program", {
        {"abp-ic03.bin", nullptr, 0x0000, 0x4000, 0xfd0dcfc9},
        {"abp-ic10.bin", nullptr, 0x4000, 0x4000, 0xa3746393},
    }},
    {"banks", {
        {"5284", "astron", 0x0000, 0x4000, 0xeec6db27},
    }},
    {"program", {
        {"5284", "astron", 0x8000, 0x4000, 0xeec6db27},
    }},
    {"banks", {
        {"5285", "astron", 0x4000, 0x4000, 0x820e154e},
    }},
    {"characters", {
        {"5280", "astron", 0x0000, 0x0800, 0x583af1ff},
        {"5281", "astron", 0x0800, 0x0800, 0x7b5c820c},
    }},
    {"sprites", {
        {"5286", "astron", 0x0000, 0x4000, 0x8eb1c28e},
        {"5338", "astron", 0x8000, 0x4000, 0x94ca5f9a},
    }},
    {"bank_prom", {
        {"5279", "astron", 0x000, 0x200, 0x8716aeb5},
    }},
    {"misc", {
        {"pr-5278.bin", "astron", 0x000, 0x100, 0xe81613da},
        {"pr-5277.bin", "astron", 0x100, 0x100, 0xbf2c33ab},
        {"pr-5276.bin", "astron", 0x200, 0x20, 0x91267e8a},
        {"pr-5275.bin", "astron", 0x220, 0x20, 0x0c872a9b},
    }},
}};

const RomSet blazer_roms{"blazer", {
    {"program", {
        {"epr-5590.bin", nullptr, 0x0000, 0x4000, 0xc06e41bb},
        {"epr-5591.bin", nullptr, 0x4000, 0x4000, 0xb179d18c},
    }},
    {"banks", {
        {"gr5592.bin", "galaxy", 0x0000, 0x4000, 0xd13715f8},
    }},
    {"program", {
        {"gr5592.bin", "galaxy", 0x8000, 0x4000, 0xd13715f8},
    }},
    {"banks", {
        {"gr5593.bin", "galaxy", 0x4000, 0x4000, 0xb0a557aa},
    }},
    {"sprites", {
        {"gr5594.bin", "galaxy", 0x0000, 0x4000, 0x4403ef5a},
        {"gr5611.bin", "galaxy", 0x4000, 0x4000, 0xb16bdfe4},
        {"gr5595.bin", "galaxy", 0x8000, 0x4000, 0xccbaec4f},
        {"gr5612.bin", "galaxy", 0xc000, 0x4000, 0xe312d080},
    }},
    {"characters", {
        {"5280", "astron", 0x0000, 0x0800, 0x583af1ff},
        {"5281", "astron", 0x0800, 0x0800, 0x7b5c820c},
    }},
    {"bank_prom", {
        {"5279", "astron", 0x000, 0x200, 0x8716aeb5},
    }},
    {"misc", {
        {"pr-5278.bin", "astron", 0x000, 0x100, 0xe81613da},
        {"pr-5277.bin", "astron", 0x100, 0x100, 0xbf2c33ab},
        {"pr-5276.bin", "astron", 0x200, 0x20, 0x91267e8a},
        {"pr-5275.bin", "astron", 0x220, 0x20, 0x0c872a9b},
    }},
}};

const RomSet galaxyp_roms{"galaxyp", {
    {"program", {
        {"epr-5613.bin", nullptr, 0x0000, 0x4000, 0x6617e702},
        {"epr-5614.bin", nullptr, 0x4000, 0x4000, 0x73ad8932},
    }},
    {"banks", {
        {"gr5592.bin", "galaxy", 0x0000, 0x4000, 0xd13715f8},
    }},
    {"program", {
        {"gr5592.bin", "galaxy", 0x8000, 0x4000, 0xd13715f8},
    }},
    {"banks", {
        {"gr5593.bin", "galaxy", 0x4000, 0x4000, 0xb0a557aa},
    }},
    {"sprites", {
        {"gr5594.bin", "galaxy", 0x0000, 0x4000, 0x4403ef5a},
        {"gr5611.bin", "galaxy", 0x4000, 0x4000, 0xb16bdfe4},
        {"gr5595.bin", "galaxy", 0x8000, 0x4000, 0xccbaec4f},
        {"gr5612.bin", "galaxy", 0xc000, 0x4000, 0xe312d080},
    }},
    {"characters", {
        {"5280", "astron", 0x0000, 0x0800, 0x583af1ff},
        {"5281", "astron", 0x0800, 0x0800, 0x7b5c820c},
    }},
    {"bank_prom", {
        {"5279", "astron", 0x000, 0x200, 0x8716aeb5},
    }},
    {"misc", {
        {"pr-5278.bin", "astron", 0x000, 0x100, 0xe81613da},
        {"pr-5277.bin", "astron", 0x100, 0x100, 0xbf2c33ab},
        {"pr-5276.bin", "astron", 0x200, 0x20, 0x91267e8a},
        {"pr-5275.bin", "astron", 0x220, 0x20, 0x0c872a9b},
    }},
}};

const RomSet astron_roms{"astron", {
    {"program", {
        {"5473c", nullptr, 0x0000, 0x4000, 0xf24baaa},
        {"5474a", nullptr, 0x4000, 0x4000, 0x5d44603d},
    }},
    {"banks", {
        {"5284", nullptr, 0x0000, 0x4000, 0xeec6db27},
    }},
    {"program", {
        {"5284", nullptr, 0x8000, 0x4000, 0xeec6db27},
    }},
    {"banks", {
        {"5285", nullptr, 0x4000, 0x4000, 0x820e154e},
    }},
    {"characters", {
        {"5280", nullptr, 0x0000, 0x0800, 0x583af1ff},
        {"5281", nullptr, 0x0800, 0x0800, 0x7b5c820c},
    }},
    {"sprites", {
        {"5286", nullptr, 0x0000, 0x4000, 0x8eb1c28e},
        {"5338", nullptr, 0x8000, 0x4000, 0x94ca5f9a},
    }},
    {"bank_prom", {
        {"5279", nullptr, 0x000, 0x200, 0x8716aeb5},
    }},
    {"misc", {
        {"pr-5278.bin", nullptr, 0x000, 0x100, 0xe81613da},
        {"pr-5277.bin", nullptr, 0x100, 0x100, 0xbf2c33ab},
        {"pr-5276.bin", nullptr, 0x200, 0x20, 0x91267e8a},
        {"pr-5275.bin", nullptr, 0x220, 0x20, 0x0c872a9b},
    }},
}};

const RomSet galaxy_roms{"galaxy", {
    {"program", {
        {"gr5633.bin", nullptr, 0x0000, 0x4000, 0x398f6b23},
        {"gr5634.bin", nullptr, 0x4000, 0x4000, 0x2c5be1b7},
    }},
    {"banks", {
        {"gr5592.bin", nullptr, 0x0000, 0x4000, 0xd13715f8},
    }},
    {"program", {
        {"gr5592.bin", nullptr, 0x8000, 0x4000, 0xd13715f8},
    }},
    {"banks", {
        {"gr5593.bin", nullptr, 0x4000, 0x4000, 0xb0a557aa},
    }},
    {"sprites", {
        {"gr5594.bin", nullptr, 0x0000, 0x4000, 0x4403ef5a},
        {"gr5611.bin", nullptr, 0x4000, 0x4000, 0xb16bdfe4},
        {"gr5595.bin", nullptr, 0x8000, 0x4000, 0xccbaec4f},
        {"gr5612.bin", nullptr, 0xc000, 0x4000, 0xe312d080},
    }},
    {"characters", {
        {"5280", "astron", 0x0000, 0x0800, 0x583af1ff},
        {"5281", "astron", 0x0800, 0x0800, 0x7b5c820c},
    }},
    {"bank_prom", {
        {"5279", "astron", 0x000, 0x200, 0x8716aeb5},
    }},
    {"misc", {
        {"pr-5278.bin", "astron", 0x000, 0x100, 0xe81613da},
        {"pr-5277.bin", "astron", 0x100, 0x100, 0xbf2c33ab},
        {"pr-5276.bin", "astron", 0x200, 0x20, 0x91267e8a},
        {"pr-5275.bin", "astron", 0x220, 0x20, 0x0c872a9b},
    }},
}};

const RomSet cobraab_roms{"cobraab", {
    {"program", {
        {"ic-1.bin", nullptr, 0x0000, 0x4000, 0x079783C7},
        {"ic-2.bin", nullptr, 0x4000, 0x2000, 0x40C0b825},
    }},
    {"characters", {
        {"ic-11.bin", nullptr, 0x0000, 0x0800, 0x5A2E8F4E},
        {"ic-12.bin", nullptr, 0x0800, 0x0800, 0x4B89D7Ed},
    }},
    {"sprites", {
        {"ic-7.bin", nullptr, 0x0000, 0x2000, 0x9E12B19C},
        {"ic-8.bin", nullptr, 0x8000, 0x2000, 0x201041C0},
    }},
    {"bank_prom", {
        {"ic-13.bin", nullptr, 0x000, 0x200, 0x3547a14c},
    }},
    {"misc", {
        {"pr-5278.bin", "astron", 0x000, 0x100, 0xe81613da},
        {"pr-5277.bin", "astron", 0x100, 0x100, 0xbf2c33ab},
        {"pr-5276.bin", "astron", 0x200, 0x20, 0x91267e8a},
        {"pr-5275.bin", "astron", 0x220, 0x20, 0x0c872a9b},
    }},
}};
