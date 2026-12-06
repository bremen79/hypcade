/*
* ____ DAPHNE COPYRIGHT NOTICE ____
*
* Copyright (C) 2003-2004 Warren Ondras (warren@dragons-lair-project.com)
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

const RomSet mach3_roms{"mach3", {
    {"program", {
        {"m3rom4.bin", nullptr, 0x6000, 0x2000, 0x8bfd5a44},
        {"m3rom3.bin", nullptr, 0x8000, 0x2000, 0xb1b045af},
        {"m3rom2.bin", nullptr, 0xA000, 0x2000, 0xfbdfb03d},
        {"m3rom1.bin", nullptr, 0xC000, 0x2000, 0x3b0ba80b},
        {"m3rom0.bin", nullptr, 0xE000, 0x2000, 0x70c12bf4},
    }},
    {"sound", {
        {"m3drom1.bin", nullptr, 0xF000, 0x1000, 0xa6e29212},
    }},
    {"speech", {
        {"m3yrom1.bin", nullptr, 0xF000, 0x1000, 0xeddf8872},
    }},
    {"sprites", {
        {"mach3fg3.bin", nullptr, 0x0000, 0x2000, 0x472128b4},
        {"mach3fg2.bin", nullptr, 0x4000, 0x2000, 0x2a59e99e},
        {"mach3fg1.bin", nullptr, 0x8000, 0x2000, 0x9b88767b},
        {"mach3fg0.bin", nullptr, 0xc000, 0x2000, 0x0bae12a5},
    }},
    {"targets", {
        {"m3target.bin", nullptr, 0x00000000, 971776, 0xa2a9f8e5},
    }},
    {"characters", {
        {"mach3bg0.bin", nullptr, 0x0000, 0x1000, 0xea2f5257},
        {"mach3bg1.bin", nullptr, 0x1000, 0x1000, 0xf543e4ce},
    }},
}};

const RomSet uvt_roms{"uvt", {
    {"program", {
        {"usvs.rm4", nullptr, 0x6000, 0x2000, 0x0d7a4072},
        {"usvs.rm3", nullptr, 0x8000, 0x2000, 0x6f32a671},
        {"usvs.rm2", nullptr, 0xA000, 0x2000, 0x36770716},
        {"usvs.rm1", nullptr, 0xC000, 0x2000, 0x697bc989},
        {"usvs.rm0", nullptr, 0xE000, 0x2000, 0x30cf6bd9},
    }},
    {"sound", {
        {"usvsdrom.1", nullptr, 0xE000, 0x2000, 0xc0b5cab0},
    }},
    {"speech", {
        {"usvsyrom.1", nullptr, 0xE000, 0x2000, 0xc3d245ca},
    }},
    {"program", {
        {"usvs.rm4", nullptr, 0x000E6000, 0x2000, 0x0d7a4072},
        {"usvs.rm3", nullptr, 0x000E8000, 0x2000, 0x6f32a671},
        {"usvs.rm2", nullptr, 0x000EA000, 0x2000, 0x36770716},
        {"usvs.rm1", nullptr, 0x000EC000, 0x2000, 0x697bc989},
        {"usvs.rm0", nullptr, 0x000EE000, 0x2000, 0x30cf6bd9},
    }},
    {"sprites", {
        {"usvs.fg3", nullptr, 0x0000, 0x4000, 0x98703015},
        {"usvs.fg2", nullptr, 0x4000, 0x4000, 0xd3990707},
        {"usvs.fg1", nullptr, 0x8000, 0x4000, 0xa2057430},
        {"usvs.fg0", nullptr, 0xC000, 0x4000, 0x7734e53f},
    }},
    {"characters", {
        {"usvs.bg0", nullptr, 0x0000, 0x1000, 0x8a0de09f},
        {"usvs.bg1", nullptr, 0x1000, 0x1000, 0x6fb64d3c},
    }},
}};

const RomSet cobram3_roms{"cobram3", {
    {"program", {
        {"bh03", nullptr, 0x8000, 0x2000, 0x755cbbf5},
        {"bh02", nullptr, 0xA000, 0x2000, 0x928ef670},
        {"bh01", nullptr, 0xC000, 0x2000, 0x7d86ab08},
        {"bh00", nullptr, 0xE000, 0x2000, 0xc19ad038},
    }},
    {"sprites", {
        {"bh05", nullptr, 0x0000, 0x2000, 0xd8f49994},
        {"bh08", nullptr, 0x4000, 0x2000, 0xd6439e2f},
        {"bh07", nullptr, 0x8000, 0x2000, 0xf94668d2},
        {"bh06", nullptr, 0xC000, 0x2000, 0xab6c7cf1},
    }},
    {"characters", {
        {"bh09", nullptr, 0x0000, 0x1000, 0x8c5dfac0},
        {"bh0a", nullptr, 0x1000, 0x1000, 0x8b8da8dc},
    }},
}};
