#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the production ROM reader with small synthetic archives and loose files."""

from pathlib import Path
import struct
import subprocess
import tempfile
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parents[2]

HARNESS = r'''
#include <cassert>
#include <cstring>
#include <fstream>
#include <string>
#include "src/io/rom_reader.h"

int main(int, char **argv)
{
    const std::string root = argv[1];
    unsigned path_lookups = 0;
    RomReader reader([&](const std::string &path) {
        ++path_lookups;
        return root + "/" + path;
    });
    const auto good_crc = crc32(0, reinterpret_cast<const Bytef *>("good"), 4);
    const auto bad_crc = crc32(0, reinterpret_cast<const Bytef *>("bad!"), 4);

    // Default lookup includes case-insensitive ZIP entries and loose shared chips.
    const auto main_chip = reader.inspect("child", "program.bin", 4);
    assert(main_chip.loaded && main_chip.size == 4 && main_chip.matches_checksum(good_crc));
    const auto shared = reader.inspect("parent", "shared.bin", 4);
    assert(shared.loaded && shared.size == 4 && shared.matches_checksum(good_crc));
    assert(!reader.inspect("parent", "missing.bin", 4).loaded);

    // A scan shares its reads, while launch reopens the file and fills memory.
    const auto saved_lookups = path_lookups;
    std::ofstream(root + "/parent/shared.bin", std::ios::binary) << "bad!";
    assert(reader.inspect("parent", "shared.bin", 4).matches_checksum(good_crc));
    assert(path_lookups == saved_lookups);
    std::uint8_t buffer[4];
    const auto fresh = reader.load("parent", "shared.bin", 4, buffer, true);
    assert(fresh.loaded && fresh.crc == bad_crc && !fresh.matches_checksum(good_crc));
    assert(std::memcmp(buffer, "bad!", 4) == 0);
    const auto unchecked = reader.load("parent", "shared.bin", 4, buffer, false);
    assert(unchecked.loaded && unchecked.crc == 0);

    // The launch caller gets bytes from the same source as the picker.
    const auto wrong = reader.inspect("wrong", "program.bin", 4);
    assert(wrong.loaded && wrong.crc == bad_crc);
    assert(reader.load("wrong", "program.bin", 4, buffer, true).loaded);
    assert(std::memcmp(buffer, "bad!", 4) == 0);

    // An absent or short ZIP member falls back to a complete loose file.
    for (auto dir : {"missing", "short"}) {
        auto fallback = reader.inspect(dir, "program.bin", 4);
        assert(fallback.loaded && fallback.matches_checksum(good_crc));
    }

    // Launch can load a prefix. Size-aware callers can reject an oversized member.
    const auto padded = reader.load("padded", "program.bin", 4, buffer, true);
    assert(padded.loaded && padded.size == 5 && padded.matches_checksum(good_crc));
    assert(std::memcmp(buffer, "good", 4) == 0);

    // The ZIP's advertised CRC is independent of the actual bytes seen by the reader.
    const auto header = reader.inspect("header", "program.bin", 4);
    assert(header.loaded && header.matches_checksum(good_crc));
}
'''


def zip_rom(root, directory, member, data):
    path = root / (directory + ".zip")
    with ZipFile(path, "w", ZIP_DEFLATED) as archive:
        archive.writestr(member, data)
    return path


def main():
    with tempfile.TemporaryDirectory(prefix="hypseus-rom-reader-") as temporary:
        work = Path(temporary)
        for directory in ("parent", "wrong", "missing", "short"):
            (work / directory).mkdir()
            member = "shared.bin" if directory == "parent" else "program.bin"
            (work / directory / member).write_bytes(b"good")

        zip_rom(work, "child", "PROGRAM.BIN", b"good")
        zip_rom(work, "wrong", "program.bin", b"bad!")
        zip_rom(work, "missing", "other.bin", b"bad!")
        zip_rom(work, "short", "program.bin", b"bad")
        zip_rom(work, "padded", "program.bin", b"good!")
        header = zip_rom(work, "header", "program.bin", b"good")
        metadata = bytearray(header.read_bytes())
        struct.pack_into("<I", metadata, metadata.index(b"PK\x03\x04") + 14, 1)
        struct.pack_into("<I", metadata, metadata.index(b"PK\x01\x02") + 16, 1)
        header.write_bytes(metadata)

        (work / "config.h").write_text("#define LINUX 1\n")
        (work / "main.cpp").write_text(HARNESS)
        exe = work / "rom-reader-test"
        sources = [ROOT / "src/io" / name for name in ("rom_reader.cpp", "mpo_fileio.cpp", "unzip.cpp")]
        subprocess.run(["c++", "-std=c++11", "-O1", "-I", str(ROOT), "-I", str(work),
                        str(work / "main.cpp"), *map(str, sources), "-lz", "-o", str(exe)],
                       check=True, timeout=60)
        subprocess.run([str(exe), str(work)], check=True, timeout=15)
    print("Native ROM reader checks passed")


if __name__ == "__main__":
    main()
