#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the production VLDP methods with a controllable player and no media."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = (root / 'src/ldp-out/ldp-vldp.cpp').read_text()


def method(name):
    start = source.index('bool ldp_vldp::' + name + '(')
    return source[start:source.index('\n}', start) + 2]


fixture = r'''
#include <cassert>
#include <cstdint>
#include <sstream>
#include <map>
#include <cstdlib>
using Sint32 = int32_t;
using Uint32 = uint32_t;
using Uint64 = uint64_t;
std::ostringstream LOGW;
#define fmt(message, ...) message
namespace sound { bool is_enabled() { return true; } }
bool need_frame_conversion() { return false; }
struct Game { unsigned get_disc_fpks() { return 23976; } } game, *g_game = &game;
#include <string>
using namespace std;
constexpr int STAT_STOPPED = 1;
bool blitting_allowed = false;
struct Player {
    int normal = 0, cached = 0;
    unsigned w = 720, h = 480, uFpks = 23976;
    bool accepted = false;
    unsigned expected = 123;
    bool search(Uint32 frame, unsigned) { assert(frame == expected); return accepted; }
    bool ok = false;
    bool open(const char *) { ++normal; return ok; }
    bool open_precached(unsigned index, const char *) {
        assert(index == 42);
        ++cached;
        return ok;
    }
} player, *g_vldp_info = &player;

struct ldp_vldp {
    map<string, unsigned> m_mPreCachedFiles;
    string m_mpeg_path, m_cur_mpeg_filename;
    bool wait_for_status(int, const char *) { return true; }
    bool open_and_block(const string &);
    bool nonblocking_search(char *);
    unsigned m_min_seek_delay = 0, m_target_mpegframe = 0, m_discvideo_width, m_discvideo_height;
    double m_seek_frames_per_ms = 0;
    bool m_audio_file_opened = false, audioOK = true;
    int audioOpens = 0;
    void audio_pause() {}
    unsigned get_current_frame() { return 0; }
    unsigned mpeg_info(string &name, unsigned frame) { name = "new"; return frame; }
    Uint64 get_audio_sample_position(unsigned frame) { return frame * 10; }
    void oggize_path(string &, const string &) {}
    bool open_audio_stream(const char *) { ++audioOpens; return true; }
    bool seek_audio(Uint64 sample) { assert(sample == m_target_mpegframe * 10 || sample == 1500000); return audioOK; }
};
'''
checks = r'''
int main() {
    Sint32 number;
    for (auto zero : {"+0", "-0", "00"}) assert(parse_frame_number(zero, number) && number == 0);
    assert(parse_frame_number("-2147483648", number) && number == INT32_MIN);
    for (auto bad : {"", "+", "1x", "2147483648", "-2147483649"}) assert(!parse_frame_number(bad, number));
    ldp_vldp disc;
    assert(!disc.open_and_block("missing"));
    assert(player.normal == 1 && player.cached == 0);
    assert(!blitting_allowed && disc.m_cur_mpeg_filename.empty());
    disc.m_mPreCachedFiles["cached"] = 42;
    assert(!disc.open_and_block("cached"));
    assert(player.normal == 1 && player.cached == 1);
    player.ok = true;
    assert(disc.open_and_block("cached") && disc.m_cur_mpeg_filename == "cached");
    assert(disc.open_and_block("plain") && disc.m_cur_mpeg_filename == "plain");
    char frame[] = "123";
    assert(!disc.nonblocking_search(frame) && disc.audioOpens == 0);
    assert(LOGW.str().find("Search failed") != string::npos);
    player.accepted = true;
    assert(disc.nonblocking_search(frame) && disc.audioOpens == 1);
    disc.audioOK = false;
    assert(!disc.nonblocking_search(frame) && disc.audioOpens == 1);
    disc.audioOK = true;
    player.uFpks = 29970;
    player.expected = 187500;
    char longClip[] = "150000";
    assert(disc.nonblocking_search(longClip));
}
'''
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)
    start = source.index('static bool parse_frame_number(')
    parser = source[start:source.index('\n}', start) + 2]
    (path / 'test.cpp').write_text(fixture + parser + method('open_and_block') + method('nonblocking_search') + checks)
    subprocess.run(['c++', '-std=c++17', '-D_GLIBCXX_ASSERTIONS', str(path / 'test.cpp'),
                    '-o', str(path / 'test')], check=True)
    subprocess.run([str(path / 'test')], check=True)
print('VLDP player checks passed')
