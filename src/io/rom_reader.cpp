/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
// SPDX-License-Identifier: GPL-3.0-or-later
#include "config.h"
#include "rom_reader.h"

#include <algorithm>
#include <memory>

namespace {
template <typename Read>
RomRead read_prefix(Read read, std::uint64_t size, unsigned bytes, std::uint8_t *destination, bool check_crc)
{
    RomRead result;
    result.size = size;
    std::uint8_t buffer[8192];
    for (unsigned offset = 0; offset < bytes;) {
        auto *data = destination ? destination + offset : buffer;
        const auto count = destination ? bytes - offset : std::min<unsigned>(bytes - offset, sizeof(buffer));
        const auto actual = read(data, count);
        if (actual <= 0 || actual > count) return result;
        if (check_crc) result.crc = crc32(result.crc, data, actual);
        offset += actual;
    }
    result.loaded = true;
    return result;
}

RomRead read_archive(unzFile archive, const char *name, unsigned bytes, std::uint8_t *destination)
{
    unz_file_info info;
    if (!archive || unzLocateFile(archive, name, 2) != UNZ_OK ||
        unzGetCurrentFileInfo(archive, &info, nullptr, 0, nullptr, 0, nullptr, 0) != UNZ_OK ||
        info.uncompressed_size < bytes || unzOpenCurrentFile(archive) != UNZ_OK) return {};

    auto result = read_prefix([archive](std::uint8_t *data, unsigned count) {
        const auto actual = unzReadCurrentFile(archive, data, count);
        return actual > 0 ? static_cast<unsigned>(actual) : 0U;
    }, info.uncompressed_size, bytes, destination, false);
    uLong crc = 0;
    unzCloseCurrentFileWithCrc(archive, &crc);
    result.crc = crc;
    return result;
}
}

RomReader::RomReader(ResolvePath resolve) : resolve(std::move(resolve)) {}

RomReader::~RomReader()
{
    if (archive) unzClose(archive);
}

RomRead RomReader::inspect(const char *directory, const char *filename, unsigned bytes)
{
    auto key = std::make_pair(std::string(directory) + "/" + filename, bytes);
    auto existing = inspected.find(key);
    if (existing != inspected.end()) return existing->second;
    return inspected.emplace(std::move(key), load(directory, filename, bytes, nullptr, true)).first->second;
}

RomRead RomReader::load(const char *directory, const char *filename, unsigned bytes,
                        std::uint8_t *destination, bool check_crc)
{
    if (archive_directory != directory) {
        if (archive) unzClose(archive);
        archive_directory = directory;
        const auto path = resolve(archive_directory + ".zip");
        archive = path.empty() ? nullptr : unzOpen(path.c_str());
    }
    auto result = read_archive(archive, filename, bytes, destination);
    // A complete ZIP member takes precedence even when its contents differ from the driver's ROM.
    if (result.loaded) return result;

    const auto path = resolve(std::string(directory) + "/" + filename);
    std::unique_ptr<mpo_io, decltype(&mpo_close)> file(
        path.empty() ? nullptr : mpo_open(path.c_str(), MPO_OPEN_READONLY), mpo_close);
    if (!file || file->size < bytes) return {};
    return read_prefix([&file](std::uint8_t *data, unsigned count) {
        MPO_BYTES_READ actual = 0;
        return mpo_read(data, count, &actual, file.get()) ? actual : 0;
    }, file->size, bytes, destination, check_crc);
}
