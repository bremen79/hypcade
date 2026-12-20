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
#include <map>
#include <string>
using namespace std;
constexpr int STAT_STOPPED = 1;
bool blitting_allowed = false;
struct Player {
    int normal = 0, cached = 0;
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
};
'''
checks = r'''
int main() {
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
}
'''
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)
    (path / 'test.cpp').write_text(fixture + method('open_and_block') + checks)
    subprocess.run(['c++', '-std=c++17', '-D_GLIBCXX_ASSERTIONS', str(path / 'test.cpp'),
                    '-o', str(path / 'test')], check=True)
    subprocess.run([str(path / 'test')], check=True)
print('VLDP player checks passed')
