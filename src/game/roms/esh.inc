/*
 * ____ DAPHNE COPYRIGHT NOTICE ____
 *
 * Copyright (C) 2001 Matt Ownby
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

const RomSet esh_roms{"esh", {
    {"program", {
        {"h8_is1.bin", nullptr, 0x0000, 0x2000, 0x114C912B},
        {"f8_is2.bin", nullptr, 0x2000, 0x2000, 0x0E3B6E62},
    }},
    {"characters", {
        {"m3_a.bin", nullptr, 0x0000, 0x1000, 0xA04736D8},
        {"l3_b.bin", nullptr, 0x1000, 0x1000, 0x9366DDE7},
        {"k3_c.bin", nullptr, 0x2000, 0x1000, 0xA936EF01},
    }},
    {"colors", {
        {"j1_rgb.bin", nullptr, 0x0000, 0x0200, 0x1E9F795F},
    }},
    {"misc", {
        {"c5_h.bin", nullptr, 0x0000, 0x0100, 0xABDE5E4B},
        {"c6_v.bin", nullptr, 0x0100, 0x0100, 0x7157BA22},
    }},
}};

const RomSet eshalt_roms{"eshalt", {
    {"program", {
        {"h8_is1.bin", "esh", 0x0000, 0x2000, 0x114C912B},
        {"f8_alt1.bin", nullptr, 0x2000, 0x2000, 0x7A562F49},
    }},
    {"characters", {
        {"m3_a.bin", "esh", 0x0000, 0x1000, 0xA04736D8},
        {"l3_b.bin", "esh", 0x1000, 0x1000, 0x9366DDE7},
        {"k3_c.bin", "esh", 0x2000, 0x1000, 0xA936EF01},
    }},
    {"colors", {
        {"j1_rgb.bin", "esh", 0x0000, 0x0200, 0x1E9F795F},
    }},
    {"misc", {
        {"c5_h.bin", "esh", 0x0000, 0x0100, 0xABDE5E4B},
        {"c6_v.bin", "esh", 0x0100, 0x0100, 0x7157BA22},
    }},
}};

const RomSet eshalt2_roms{"eshalt2", {
    {"program", {
        {"h8_alt2.bin", nullptr, 0x0000, 0x2000, 0x8D27D363},
        {"f8_is2.bin", "esh", 0x2000, 0x2000, 0x0E3B6E62},
    }},
    {"characters", {
        {"m3_a.bin", "esh", 0x0000, 0x1000, 0xA04736D8},
        {"l3_b.bin", "esh", 0x1000, 0x1000, 0x9366DDE7},
        {"k3_c.bin", "esh", 0x2000, 0x1000, 0xA936EF01},
    }},
    {"colors", {
        {"j1_rgb.bin", "esh", 0x0000, 0x0200, 0x1E9F795F},
    }},
    {"misc", {
        {"c5_h.bin", "esh", 0x0000, 0x0100, 0xABDE5E4B},
        {"c6_v.bin", "esh", 0x0100, 0x0100, 0x7157BA22},
    }},
}};

const RomSet eshfix7_roms{"eshfix7", {
    {"program", {
        {"h8_is1.bin", "esh", 0x0000, 0x2000, 0x114C912B},
        {"f8_is2-fixed.bin", nullptr, 0x2000, 0x2000, 0x1F05561D},
    }},
    {"characters", {
        {"m3_a.bin", "esh", 0x0000, 0x1000, 0xA04736D8},
        {"l3_b.bin", "esh", 0x1000, 0x1000, 0x9366DDE7},
        {"k3_c.bin", "esh", 0x2000, 0x1000, 0xA936EF01},
    }},
    {"colors", {
        {"j1_rgb.bin", "esh", 0x0000, 0x0200, 0x1E9F795F},
    }},
    {"misc", {
        {"c5_h.bin", "esh", 0x0000, 0x0100, 0xABDE5E4B},
        {"c6_v.bin", "esh", 0x0100, 0x0100, 0x7157BA22},
    }},
}};

const RomSet eshfix7alt_roms{"eshfix7alt", {
    {"program", {
        {"h8_is1.bin", "esh", 0x0000, 0x2000, 0x114C912B},
        {"f8_is2-fixed-alt.bin", nullptr, 0x2000, 0x2000, 0x6B681736},
    }},
    {"characters", {
        {"m3_a.bin", "esh", 0x0000, 0x1000, 0xA04736D8},
        {"l3_b.bin", "esh", 0x1000, 0x1000, 0x9366DDE7},
        {"k3_c.bin", "esh", 0x2000, 0x1000, 0xA936EF01},
    }},
    {"colors", {
        {"j1_rgb.bin", "esh", 0x0000, 0x0200, 0x1E9F795F},
    }},
    {"misc", {
        {"c5_h.bin", "esh", 0x0000, 0x0100, 0xABDE5E4B},
        {"c6_v.bin", "esh", 0x0100, 0x0100, 0x7157BA22},
    }},
}};

const RomSet eshfix7alt2_roms{"eshfix7alt2", {
    {"program", {
        {"h8_alt2.bin", "eshalt2", 0x0000, 0x2000, 0x8D27D363},
        {"f8_is2-fixed.bin", nullptr, 0x2000, 0x2000, 0x1F05561D},
    }},
    {"characters", {
        {"m3_a.bin", "esh", 0x0000, 0x1000, 0xA04736D8},
        {"l3_b.bin", "esh", 0x1000, 0x1000, 0x9366DDE7},
        {"k3_c.bin", "esh", 0x2000, 0x1000, 0xA936EF01},
    }},
    {"colors", {
        {"j1_rgb.bin", "esh", 0x0000, 0x0200, 0x1E9F795F},
    }},
    {"misc", {
        {"c5_h.bin", "esh", 0x0000, 0x0100, 0xABDE5E4B},
        {"c6_v.bin", "esh", 0x0100, 0x0100, 0x7157BA22},
    }},
}};
