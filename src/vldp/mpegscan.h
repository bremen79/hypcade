/*
 * ____ VLDP COPYRIGHT NOTICE ____
 *
 * Copyright (C) 2001 Matt Ownby
 *
 * This file is part of VLDP, a virtual laserdisc player.
 *
 * VLDP is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * VLDP is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#ifndef VLDP_MPEGSCAN_H
#define VLDP_MPEGSCAN_H
#include <cstdint>
#include <functional>

namespace mpegscan
{
inline bool has_sequence_header(const unsigned char *bytes)
{
    return bytes[0] == 0 && bytes[1] == 0 && bytes[2] == 1 && bytes[3] == 0xb3;
}

using Read = std::function<unsigned int(void *, unsigned int)>;
// Called with bytes read so far. Returning false cancels the scan.
using Progress = std::function<bool(uint64_t)>;
bool write_index(const char *path, uint64_t size, const Read &read, const Progress &progress);
}
#endif
