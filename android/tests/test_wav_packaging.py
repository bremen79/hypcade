#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check that each original WAV resolves to byte-identical, compressed APK audio."""

import argparse
from pathlib import Path
import re
import zipfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--apk', action='append', type=Path, required=True)
args = parser.parse_args()
root = Path(__file__).resolve().parents[2]
alias_source = (root / 'src/io/android_wav_aliases.inc').read_text()
aliases = dict(re.findall(r'^WAV_ALIAS\("([^"]+)", "([^"]+)"\)$', alias_source, re.M))
originals = {path.relative_to(root).as_posix(): path for path in (root / 'sound').rglob('*.wav')}
assert originals and aliases.keys() <= originals.keys()
assert aliases.values() and all(name in originals for name in aliases.values())

prefix = 'assets/hypseus/'
expected_entries = {name: prefix + aliases.get(name, name) + '.bin' for name in originals}
for apk in args.apk:
    with zipfile.ZipFile(apk) as archive:
        entries = [entry for entry in archive.infolist()
                   if entry.filename.startswith(prefix + 'sound/') and entry.filename.endswith('.wav.bin')]
        actual = {entry.filename for entry in entries}
        expected = set(expected_entries.values())
        assert actual == expected and len(entries) == len(actual), (expected - actual, actual - expected)
        assert all(entry.compress_type == zipfile.ZIP_DEFLATED for entry in entries)
        assert not set(archive.namelist()) & {prefix + name for name in originals}

        payloads = {entry.filename: archive.read(entry) for entry in entries}
        assert len(set(payloads.values())) == len(entries), 'Duplicate audio in the APK'
        for name, path in originals.items():
            assert payloads[expected_entries[name]] == path.read_bytes(), name

        total = sum(entry.compress_size for entry in entries)
        print(f'{apk.name}: {len(originals)} original names, {len(entries)} unique WAVs, {total:,} compressed bytes')
