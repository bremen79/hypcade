/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include "unzip.h"

struct RomRead {
    bool loaded = false;
    std::uint64_t size = 0;
    std::uint32_t crc = 0;

    bool matches_checksum(std::uint32_t expected) const { return !expected || crc == expected; }
};

// The caller supplies its path rules and decides how to handle size and checksum differences.
class RomReader {
public:
    using ResolvePath = std::function<std::string(const std::string &)>;

    explicit RomReader(ResolvePath resolve);
    ~RomReader();
    RomReader(const RomReader &) = delete;
    RomReader &operator=(const RomReader &) = delete;

    RomRead inspect(const char *directory, const char *filename, unsigned bytes);
    RomRead load(const char *directory, const char *filename, unsigned bytes,
                 std::uint8_t *destination, bool check_crc);

private:
    ResolvePath resolve;
    std::string archive_directory;
    unzFile archive = nullptr;
    std::map<std::pair<std::string, unsigned>, RomRead> inspected;
};
