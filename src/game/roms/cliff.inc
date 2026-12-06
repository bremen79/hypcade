/*
 * ____ DAPHNE COPYRIGHT NOTICE ____
 *
 * Copyright (C) 2001 Matt Ownby / 2023 DirtBagXon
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

const RomSet cliff_roms{"cliff", {
    {"program", {
        {"cliff_u1.bin", nullptr, 0x0000, 0x2000, 0xA86EC38F},
        {"cliff_u2.bin", nullptr, 0x2000, 0x2000, 0xB8D33B6B},
        {"cliff_u3.bin", nullptr, 0x4000, 0x2000, 0x75A64CD2},
        {"cliff_u4.bin", nullptr, 0x6000, 0x2000, 0x906B2AF1},
        {"cliff_u5.bin", nullptr, 0x8000, 0x2000, 0x5922E710},
    }},
}};

const RomSet gtg_roms{"gtg", {
    {"program", {
        {"gtg.rm0", nullptr, 0x0000, 0x2000, 0xD8EFDDEA},
        {"gtg.rm1", nullptr, 0x2000, 0x2000, 0x69953D38},
        {"gtg.rm2", nullptr, 0x4000, 0x2000, 0xB043E205},
        {"gtg.rm3", nullptr, 0x6000, 0x2000, 0xEC305F5E},
        {"gtg.rm4", nullptr, 0x8000, 0x2000, 0x9E4C8AA2},
    }},
}};

const RomSet cliffalt_roms{"cliffalt", {
    {"program", {
        {"cliff_alt_0.bin", nullptr, 0x0000, 0x2000, 0x27CAA67C},
        {"cliff_alt_1.bin", nullptr, 0x2000, 0x2000, 0x6E5F1515},
        {"cliff_alt_2.bin", nullptr, 0x4000, 0x2000, 0x045F895D},
        {"cliff_alt_3.bin", nullptr, 0x6000, 0x2000, 0x54CDB4A1},
    }},
}};

const RomSet cliffalt2_roms{"cliffalt2", {
    {"program", {
        {"cliff_alt2_0.bin", nullptr, 0x0000, 0x2000, 0x598D57FC},
        {"cliff_alt2_1.bin", nullptr, 0x2000, 0x2000, 0x7BCE618E},
        {"cliff_alt2_2.bin", nullptr, 0x4000, 0x2000, 0x65D2B984},
        {"cliff_alt2_3.bin", nullptr, 0x6000, 0x2000, 0xF43A5269},
    }},
}};

const RomSet cliff_ox_roms{"cliff_ox", {
    {"program", {
        {"cliff-0X_u0.bin", nullptr, 0x0000, 0x2000, 0x8A3DFF2C},
        {"cliff-0X_u1.bin", nullptr, 0x2000, 0x2000, 0xEC2C00A9},
        {"cliff-0X_u2.bin", nullptr, 0x4000, 0x2000, 0x3423C748},
        {"cliff-0X_u3.bin", nullptr, 0x6000, 0x2000, 0x60A8DE46},
        {"cliff-0X_u4.bin", nullptr, 0x8000, 0x2000, 0xB05438f8},
    }},
}};
