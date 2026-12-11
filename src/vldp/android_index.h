// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef HYPCADE_ANDROID_INDEX_H
#define HYPCADE_ANDROID_INDEX_H
#include "index_format.h"
#include "mpegscan.h"
#include "../io/android_storage.h"
#include <sys/stat.h>
#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <unistd.h>

// Check the entire table, not just its presence or header. -1 marks non-I frames.
template<class Header>
bool android_index_valid(FILE *file, uint64_t media_size, unsigned version, unsigned max_frames)
{
    Header header{};
    rewind(file);
    if (fread(&header, sizeof(header), 1, file) != 1 || header.version != version ||
        header.finished != 1 || header.uses_fields > 1 || header.length != media_size) return false;
    unsigned frames = 0;
    bool has_keyframe = false;
    uint64_t offset;
    size_t bytes;
    while ((bytes = fread(&offset, 1, sizeof(offset), file)) != 0) {
        if (bytes != sizeof(offset) || ++frames > max_frames) return false;
        if (offset != UINT64_MAX) {
            if (offset >= media_size) return false;
            has_keyframe = true;
        }
    }
    return !ferror(file) && frames && has_keyframe;
}

inline std::string android_index_cache(const std::string &media, uint64_t size,
                                      time_t modified, const std::string &home)
{
    return home + "/indexes/" + android_path_key(android_absolute_path(media) + ":" +
        std::to_string(size) + ":" + std::to_string(modified)) + ".dat";
}
inline bool android_index_file_valid(const std::string &name, uint64_t size)
{
    FILE *file = fopen(name.c_str(), "rb");
    if (!file) return false;
    bool valid = android_index_valid<dat_header>(file, size, DAT_VERSION, 512000);
    fclose(file);
    return valid;
}
// Stage beside the destination; failure leaves any existing index untouched.
template<class Generate>
bool android_index_publish(const std::string &destination, Generate generate)
{
    std::string pattern = destination + ".tmp-XXXXXX";
    std::vector<char> path(pattern.begin(), pattern.end());
    path.push_back('\0');
    int fd = mkstemp(path.data());
    if (fd < 0) return false;
    close(fd);
    bool ok = generate(path.data());
    if (ok) ok = rename(path.data(), destination.c_str()) == 0;
    if (!ok) remove(path.data());
    return ok;
}

template<class Generate>
std::string android_get_or_create_index(const std::string &media, uint64_t size,
                                        time_t modified, const std::string &home, Generate generate)
{
    if (media.size() < 3 || !size) return {};
    const std::string sidecar = media.substr(0, media.size() - 3) + "dat";
    if (sidecar != media && android_index_file_valid(sidecar, size)) return sidecar;
    const std::string cache = android_index_cache(media, size, modified, home);
    if (android_index_file_valid(cache, size)) return cache;

    auto write_valid_index = [&](const char *path) {
        return generate(path) && android_index_file_valid(path, size);
    };
    if (sidecar != media && android_index_publish(sidecar, write_valid_index)) return sidecar;
    if (android_index_publish(cache, write_valid_index)) return cache;
    return {};
}

enum class AndroidVideoIndex { Failed, Reused, Created };

inline AndroidVideoIndex android_prepare_video_index(const std::string &media, const std::string &home,
                                                     const mpegscan::Progress &progress)
{
    struct stat info{};
    if (stat(media.c_str(), &info) != 0 || !S_ISREG(info.st_mode) || info.st_size <= 0)
        return AndroidVideoIndex::Failed;

    bool created = false;
    const auto index = android_get_or_create_index(media, info.st_size, info.st_mtime, home,
        [&](const char *path) {
            FILE *file = fopen(media.c_str(), "rb");
            if (!file) return false;
            auto unchanged = [&] {
                struct stat current{};
                return fstat(fileno(file), &current) == 0 &&
                    current.st_size == info.st_size && current.st_mtime == info.st_mtime;
            };
            unsigned char header[8];
            created = unchanged() && fread(header, 1, sizeof(header), file) == sizeof(header) &&
                mpegscan::has_sequence_header(header) && fseek(file, 0, SEEK_SET) == 0 &&
                mpegscan::write_index(path, info.st_size, [&](void *buffer, unsigned int count) {
                    return fread(buffer, 1, count, file);
                }, progress) && unchanged();
            fclose(file);
            return created;
        });
    if (index.empty()) return AndroidVideoIndex::Failed;
    return created ? AndroidVideoIndex::Created : AndroidVideoIndex::Reused;
}
#endif
