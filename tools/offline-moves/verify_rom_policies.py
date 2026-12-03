#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Verify any registered ROM policy sequentially with its original CPU/player.

The common source bundle supplies both calculated objectives. Backends skip
identical policies and replay delivered inputs in an independent machine.
No Android emulator or video files are used.
"""
import argparse
import json
from pathlib import Path
import subprocess
import sys

from rom_registry import PROFILES

ROOT = Path(__file__).resolve().parent


def backend(game):
    spec = PROFILES[game]
    if spec['decoder'] == 'i86':
        return 'verify_ace91.py', ['--game', game]
    if spec['decoder'] == 'euro_dl':
        return 'verify_euro_policies.py', ['--game', game]
    if spec['hardware'] == 'euro':
        return 'verify_european_ace.py', []
    return 'verify_cine_policies.py', ['--game', game]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--roms', type=Path, required=True)
    p.add_argument('--candidate', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--game', action='append', choices=PROFILES)
    p.add_argument('--production-guidance',action='store_true',help='Exercise APK adapters for relocated/i86 Space Ace')
    a = p.parse_args()
    profiles = json.loads((a.candidate/'manifest.json').read_text())['profiles']
    games = a.game or profiles
    if any(game not in profiles for game in games):
        p.error('Requested ROM is absent from the candidate bundle')
    a.output.mkdir(parents=True, exist_ok=True)
    results = {}
    for game in dict.fromkeys(games):
        script, options = backend(game)
        if a.production_guidance and script in ('verify_ace91.py','verify_european_ace.py'):options+=['--production-guidance']
        subprocess.run([sys.executable, str(ROOT/script), '--roms', str(a.roms.resolve()),
                        '--candidate', str(a.candidate.resolve()),
                        '--output', str((a.output/game).resolve()), *options], check=True)
        results[game] = json.loads((a.output/game/'report.json').read_text())['all_passed']
        (a.output/'report.json').write_text(json.dumps(dict(results=results,
            all_passed=len(results)==len(set(games)) and all(results.values())), indent=2)+'\n')


if __name__ == '__main__':
    main()
