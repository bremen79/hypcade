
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

#include "mpegscan.h"
#include "index_format.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <memory>

namespace mpegscan
{
namespace
{
class Scanner
{
public:
    bool scan(FILE *output, const unsigned char *buffer, unsigned int count)
    {
        for (unsigned int i = 0; i < count; ++i, ++position) {
            const unsigned char byte = buffer[i];
            switch (state) {
            case State::Search:
                if ((recent & 0xffffffu) == 1) {
                    if (byte == 0) {
                        picture = position >= 3 ? position - 3 : 0;
                        state = State::Picture;
                        payload_bytes = 0;
                    } else if (byte == 0xb5) {
                        state = State::Extension;
                        payload_bytes = 0;
                    }
                }
                break;
            case State::Picture:
                if (++payload_bytes == 2) {
                    // This field is in the second byte after the start code.
                    const uint64_t offset = ((byte >> 3) & 3) == 1 ? picture : UINT64_MAX;
                    if (fwrite(&offset, sizeof(offset), 1, output) != 1) return false;
                    state = State::Search;
                }
                break;
            case State::Extension:
                if (payload_bytes == 0) picture_extension = (byte >> 4) == 8;
                if (++payload_bytes == 3) {
                    if (picture_extension) {
                        const unsigned structure = byte & 3;
                        fields |= structure == 1 || structure == 2;
                        frames |= structure == 3;
                    }
                    state = State::Search;
                }
                break;
            }
            recent = (recent << 8) | byte;
        }
        return true;
    }

    bool consistent() const { return !fields || !frames; }
    bool uses_fields() const { return fields; }

private:
    enum class State { Search, Picture, Extension };
    State state = State::Search;
    uint32_t recent = 0;
    uint64_t position = 0, picture = 0;
    unsigned payload_bytes = 0;
    bool picture_extension = false, fields = false, frames = false;
};
}

bool write_index(const char *path, uint64_t size, const Read &read, const Progress &progress)
{
    constexpr unsigned int chunk = 200000;
    std::unique_ptr<unsigned char, decltype(&free)> buffer(
        static_cast<unsigned char *>(malloc(chunk)), &free);
    if (!buffer || !size || !progress(0)) return false;

    FILE *output = fopen(path, "wb");
    if (!output) return false;

    dat_header header{};
    header.version = DAT_VERSION;
    header.length = size;
    bool ok = fwrite(&header, sizeof(header), 1, output) == 1;
    Scanner scanner;
    for (uint64_t pos = 0; ok && pos < size;) {
        const auto count = static_cast<unsigned int>(std::min<uint64_t>(chunk, size - pos));
        ok = read(buffer.get(), count) == count && scanner.scan(output, buffer.get(), count);
        pos += count;
        if (ok) ok = progress(pos);
    }

    if (ok && scanner.consistent()) {
        header.finished = 1;
        header.uses_fields = scanner.uses_fields();
        ok = fseek(output, 0, SEEK_SET) == 0 && fwrite(&header, sizeof(header), 1, output) == 1;
    } else {
        ok = false;
    }

    if (fclose(output) != 0) ok = false;
    if (!ok) remove(path);
    return ok;
}
}
