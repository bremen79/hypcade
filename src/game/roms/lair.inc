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

const RomSet lair_roms{"lair", {
    {"program", {
        {"dl_f2_u1.bin", nullptr, 0x0000, 0x2000, 0xF5EA3B9D},
        {"dl_f2_u2.bin", nullptr, 0x2000, 0x2000, 0xDCC1DFF2},
        {"dl_f2_u3.bin", nullptr, 0x4000, 0x2000, 0xAB514E5B},
        {"dl_f2_u4.bin", nullptr, 0x6000, 0x2000, 0xF5EC23D2},
    }},
}};

const RomSet lair_f_roms{"lair_f", {
    {"program", {
        {"dl_f_u1.bin", nullptr, 0x0000, 0x2000, 0x06fc6941},
        {"dl_f2_u2.bin", "lair", 0x2000, 0x2000, 0xdcc1dff2},
        {"dl_f2_u3.bin", "lair", 0x4000, 0x2000, 0xab514e5b},
        {"dl_f_u4.bin", nullptr, 0x6000, 0x2000, 0xa817324e},
    }},
}};

const RomSet lair_e_roms{"lair_e", {
    {"program", {
        {"dl_e_u1.bin", nullptr, 0x0000, 0x2000, 0x02980426},
        {"dl_e_u2.bin", nullptr, 0x2000, 0x2000, 0x979d4c97},
        {"dl_e_u3.bin", nullptr, 0x4000, 0x2000, 0x897bf075},
        {"dl_e_u4.bin", nullptr, 0x6000, 0x2000, 0x4ebffba5},
    }},
}};

const RomSet dle11_roms{"dle11", {
    {"program", {
        {"dle11u1l.bin", nullptr, 0x0000, 0x2000, 0x9E65B33D},
        {"dle11u2l.bin", nullptr, 0x2000, 0x2000, 0xF16FA36F},
        {"dle11u3l.bin", nullptr, 0x4000, 0x2000, 0xB8D07A16},
        {"dle11u4l.bin", nullptr, 0x6000, 0x2000, 0x20FC79B7},
    }},
}};

const RomSet dle21_roms{"dle21", {
    {"program", {
        {"DLE21_U1.bin", nullptr, 0x0000, 0x2000, 0x4F8AF481},
        {"DLE21_U2.bin", nullptr, 0x2000, 0x2000, 0x5FCA04C5},
        {"DLE21_U3.bin", nullptr, 0x4000, 0x2000, 0xC14F36B3},
    }},
}};

const RomSet dle20_roms{"dle20", {
    {"program", {
        {"DLE20_U1.bin", nullptr, 0x0000, 0x2000, 0x0ACA15B4},
        {"DLE20_U2.bin", nullptr, 0x2000, 0x2000, 0x1CEA7622},
        {"DLE20_U3.bin", nullptr, 0x4000, 0x2000, 0x21A7E7CA},
        {"DLE20_U4.bin", nullptr, 0x6000, 0x2000, 0x4AE26073},
    }},
}};

const RomSet ace_roms{"ace", {
    {"program", {
        {"sa_a3_u1.bin", nullptr, 0x0000, 0x2000, 0x427522D0},
        {"sa_a3_u2.bin", nullptr, 0x2000, 0x2000, 0x18D0262D},
        {"sa_a3_u3.bin", nullptr, 0x4000, 0x2000, 0x4646832D},
        {"sa_a3_u4.bin", nullptr, 0x6000, 0x2000, 0x57DB2A79},
        {"sa_a3_u5.bin", nullptr, 0x8000, 0x2000, 0x85CBCDC4},
    }},
}};

const RomSet ace_a2_roms{"ace_a2", {
    {"program", {
        {"sa_a2_u1.bin", nullptr, 0x0000, 0x2000, 0x71b39e27},
        {"sa_a3_u2.bin", "ace", 0x2000, 0x2000, 0x18D0262D},
        {"sa_a3_u3.bin", "ace", 0x4000, 0x2000, 0x4646832D},
        {"sa_a3_u4.bin", "ace", 0x6000, 0x2000, 0x57DB2A79},
        {"sa_a3_u5.bin", "ace", 0x8000, 0x2000, 0x85CBCDC4},
    }},
}};

const RomSet ace_a_roms{"ace_a", {
    {"program", {
        {"sa_a_u1.bin", nullptr, 0x0000, 0x2000, 0x8eb1889e},
        {"sa_a3_u2.bin", "ace", 0x2000, 0x2000, 0x18D0262D},
        {"sa_a3_u3.bin", "ace", 0x4000, 0x2000, 0x4646832D},
        {"sa_a3_u4.bin", "ace", 0x6000, 0x2000, 0x57DB2A79},
        {"sa_a3_u5.bin", "ace", 0x8000, 0x2000, 0x85CBCDC4},
    }},
}};

const RomSet sae_roms{"sae", {
    {"program", {
        {"sae10_u1.bin", nullptr, 0x0000, 0x2000, 0xCBC5E425},
        {"sae10_u2.bin", nullptr, 0x2000, 0x2000, 0x71A26F47},
        {"sae10_u3.bin", nullptr, 0x4000, 0x2000, 0xBAC5CDD8},
        {"sae10_u4.bin", nullptr, 0x6000, 0x2000, 0xE18380F9},
        {"sae10_u5.bin", nullptr, 0x8000, 0x2000, 0x8A536CB0},
    }},
}};

const RomSet lair_a_roms{"lair_a", {
    {"program", {
        {"dl_a_u1.bin", nullptr, 0x0000, 0x2000, 0xd76e83ec},
        {"dl_a_u2.bin", nullptr, 0x2000, 0x2000, 0xa6a723d8},
        {"dl_a_u3.bin", nullptr, 0x4000, 0x2000, 0x52c59014},
        {"dl_a_u4.bin", nullptr, 0x6000, 0x2000, 0x924d12f2},
        {"dl_a_u5.bin", nullptr, 0x8000, 0x2000, 0x6ec2f9c1},
    }},
}};

const RomSet lair_b_roms{"lair_b", {
    {"program", {
        {"dl_a_u1.bin", "lair_a", 0x0000, 0x2000, 0xd76e83ec},
        {"dl_b_u2.bin", nullptr, 0x2000, 0x2000, 0x6751103d},
        {"dl_a_u3.bin", "lair_a", 0x4000, 0x2000, 0x52c59014},
        {"dl_a_u4.bin", "lair_a", 0x6000, 0x2000, 0x924d12f2},
        {"dl_a_u5.bin", "lair_a", 0x8000, 0x2000, 0x6ec2f9c1},
    }},
}};

const RomSet lair_c_roms{"lair_c", {
    {"program", {
        {"dl_c_u1.bin", nullptr, 0x0000, 0x2000, 0xcebfe26a},
        {"dl_b_u2.bin", "lair_b", 0x2000, 0x2000, 0x6751103d},
        {"dl_a_u3.bin", "lair_a", 0x4000, 0x2000, 0x52c59014},
        {"dl_a_u4.bin", "lair_a", 0x6000, 0x2000, 0x924d12f2},
        {"dl_a_u5.bin", "lair_a", 0x8000, 0x2000, 0x6ec2f9c1},
    }},
}};

const RomSet lair_d_roms{"lair_d", {
    {"program", {
        {"dl_d_u1.bin", nullptr, 0x0000, 0x2000, 0x0b5ab120},
        {"dl_d_u2.bin", nullptr, 0x2000, 0x2000, 0x93ebfffb},
        {"dl_d_u3.bin", nullptr, 0x4000, 0x2000, 0x22e6591f},
        {"dl_d_u4.bin", nullptr, 0x6000, 0x2000, 0x5f7212cb},
        {"dl_d_u5.bin", nullptr, 0x8000, 0x2000, 0x2b469c89},
    }},
}};

const RomSet lair_n1_roms{"lair_n1", {
    {"program", {
        {"dl_n1_u1.bin", nullptr, 0x0000, 0x2000, 0xa1856eac},
        {"dl_n1_u2.bin", nullptr, 0x2000, 0x2000, 0x1b34406f},
        {"dl_n1_u3.bin", nullptr, 0x4000, 0x2000, 0xcf3f4d3c},
        {"dl_n1_u4.bin", nullptr, 0x6000, 0x2000, 0xa98880c5},
        {"dl_n1_u5.bin", nullptr, 0x8000, 0x2000, 0x17b7336b},
    }},
}};

const RomSet lair_x_roms{"lair_x", {
    {"program", {
        {"dl_x_u1.bin", nullptr, 0x0000, 0x2000, 0xEA6D5498},
        {"dl_x_u2.bin", nullptr, 0x2000, 0x2000, 0xFFE84A95},
        {"dl_x_u3.bin", nullptr, 0x4000, 0x2000, 0x6363FD84},
        {"dl_x_u4.bin", nullptr, 0x6000, 0x2000, 0x84CABB86},
        {"dl_x_u5.bin", nullptr, 0x8000, 0x2000, 0x8CC8F073},
    }},
}};
