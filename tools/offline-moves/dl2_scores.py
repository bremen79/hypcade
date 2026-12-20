#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Analyze DL2 score windows and optionally verify a death-free input witness."""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import zipfile
import zlib

import verify_dl2_watch as watch
from dl2_polling import minimum_loss

CAP = 65535 // 10
# Playback latencies in search order, including startup and the US retry of
# seek 5547. These are test conditions, never inputs to the APK.
VBLANK_SEEKS = {
    'lair2': (17, 17, 17, 17, 17, 402, 17, 677, 17, 897, 17, 1172, 2987, 1227,
              17, 3482, 1117, 17, 1612, 1777, 17, 2767, 17, 842, 1447, 17, 512,
              17, 787, 732, 17, 1227, 17, 1337, 512, 512),
    'lair2_319_euro': (17, 17, 17, 17, 17, 402, 17, 347, 17, 3427, 17, 347, 1062,
                       17, 2327, 72, 17, 347, 347, 17, 787, 17, 2217, 127, 17, 237,
                       17, 17, 182, 17, 457, 17, 732, 3317, 127),
}
STAGES = ((1,), (2,), (3,), (4, 5), (6, 7), (8, 9), (10, 11), (12, 13), (14, 15), (16,))


def profiles():
    source = (watch.REPO / 'android/app/jni/arcade_dl2.h').read_text()
    rows = re.findall(r'\{"(lair2[^"]*)",(\d+),(0x[0-9a-f]+)U,([^}]+)\}', source)
    if len(rows) != 9:
        raise ValueError('Check DL2 profile layout')
    return {game: (int(crc, 0), tuple(int(x, 0) for x in fields.split(',')))
            for game, _, crc, fields in rows}


def load(path, crc):
    with zipfile.ZipFile(path) as archive:
        chips = [entry for entry in archive.infolist() if entry.file_size == 65536 and entry.CRC == crc]
        if len(chips) != 1:
            raise ValueError(f'Expected one matching DL2 program in {path}')
        return archive.read(chips[0])


def inventory(rom, profile):
    crc, (player, _, table, frame, _, closes, _, count, _) = profile
    if len(rom) != 65536 or zlib.crc32(rom) != crc:
        raise ValueError('Unrecognized program')
    word = lambda n: struct.pack('<H', n)
    score = word(player + 6)
    # Check the unsigned display division, treasure bonus and timed award.
    timed = b'\xa1' + word(closes) + b'\x2b\x06' + word(frame) + b'\x40'
    index = b'\x8b\x1e' + word(player) + b'\xd1\xe3'
    if (b'\x8b\x87' + score + bytes.fromhex('b9 0a 00 2b d2 f7 f1') not in rom
            or b'\x81\x87' + score + word(999) not in rom
            or not any(timed + extra + b'\x01\x87' + score in rom for extra in (b'', index))):
        raise ValueError('Unrecognized score instructions')
    return list(struct.iter_unpack('<BBHHHHHBB', rom[table:table + count * 14]))


def retry_requires_death(rom, profile):
    # The US and European 3.19 scans branch past the entire item list
    # while this flag is zero. Its setter immediately decrements lives.
    player = profile[1][0]
    flag = struct.pack('<H', player - 24)
    if b'\x83\x3e' + flag + b'\x00\x74\x28\x80\x3f\x00' not in rom:
        return False
    lives = struct.pack('<H', player + 2)
    setter = b'\xb8\xff\xff\xa3' + flag
    decrement = b'\x83\xbf' + lives + b'\x00\x74\x04\xff\x8f' + lives
    if (b'\xc7\x06' + flag + b'\x00\x00' not in rom or rom.count(setter) != 1
            or decrement not in rom[rom.index(setter):rom.index(setter)+32]):
        raise ValueError('Check death flag')
    return True


def stage_value(records, scene, counter, expanded, blocks=None):
    """Exact upper endpoint if every first frame is observable."""
    total = ordinary = items = 0
    for kind, _, start, end, opening, cue, close, stage, _ in records:
        if stage != scene:
            continue
        if blocks is not None:
            if kind == 0 and scene not in (2, 3):
                blocks.append([])
            if kind == 4:
                # The interrupted ordinary record restarts after the pickup.
                blocks.append([blocks[-1].pop()])
        if kind == 4:
            items += 1
        if kind not in (0, 1, 5):
            continue
        if counter > 40 or (expanded and scene >= 6):
            close += 40 - counter
            if close < cue:
                close = cue + 1
        if close <= opening:
            raise ValueError('Empty input window')
        if blocks is not None:
            blocks[-1].append((start, opening, close, end))
        total += close - opening + 1
        ordinary += 1
        if stage > 3:
            counter = min(99, counter + 1)
    return total, ordinary, items, counter - 25 if counter > 25 else counter


def relative_windows(blocks):
    return [tuple((opening - block[0][0], close - block[0][0], end - block[0][0])
                  for _, opening, close, end in block) for block in blocks]


def plan(records, expanded, repeatable, philips, prompts=False):
    # Collapse mirrors at each stage. A different outgoing difficulty would
    # require a separate suffix for each counter value.
    counter = total = ordinary = items = 0
    blocks = None if repeatable or not expanded else []
    for pair in STAGES:
        options = [stage_value(records, scene, counter, expanded) for scene in pair]
        if len({row[1:] for row in options}) != 1:
            raise ValueError('Mirror changes stage boundary')
        if blocks is not None:
            stage_value(records, pair[0], counter, expanded, blocks)
            if len(pair) == 2:
                mirror = []
                stage_value(records, pair[1], counter, expanded, mirror)
                if relative_windows(mirror) != relative_windows(blocks[-len(mirror):]):
                    raise ValueError('Mirrors differ in polling schedule')
        points, moves, treasures, counter = max(options)
        total += points + 999 * treasures
        ordinary += moves
        items += treasures
        if pair == (12, 13):
            if (ordinary, items, moves, treasures) != (254, 11, 50, 2):
                raise ValueError('Unexpected replay boundary')
            loop = min(row[0] for row in options)
    if (ordinary, items) != (302, 11):
        raise ValueError('Unexpected route')
    # With consecutive accepted frames the possible losses form an interval.
    # The reserve selects a candidate only. Real polling skips some frames.
    cycles = 0
    if repeatable:
        reserve = 1.8 if philips else 0.42
        cycles = math.ceil((CAP * 10 + 2 - (total - 2 * 999) + ordinary * reserve)
                           / (loop - 50 * reserve))
    result = dict(first_frame_raw=total, first_frame_score=total // 10, cycles=cycles)
    if blocks is not None:
        loss = sum(minimum_loss(block, philips, prompts) for block in relative_windows(blocks))
        result['polling_upper_raw'] = total - loss
    return result


def verify(result, trace, records, cycles):
    if not (result['complete'] and result['no_life_loss'] and result['losses'] == 0
            and result['lives'] == 3 and result['record'] == len(records) - 2
            and records[-2][0] == 5 and records[-2][3] <= result['actual_frame'] <= records[-2][3] + 2):
        raise ValueError(f'No one-life completion: {result}')
    moves = bonuses = previous = last_ms = 0
    footer = first = None
    sampled = 0
    taps = []
    action = None
    for line in trace.splitlines():
        if line.startswith('F '):
            first = int(line.split()[1])
        elif line.startswith('T '):
            index, when, button = map(int, line.split()[1:])
            if not moves or index != moves or button != action or when <= last_ms + 100 or (when-last_ms) % 17:
                raise ValueError('Bad repeat press')
            taps.append([index, when - last_ms])
            last_ms = when
        elif line.startswith('D '):
            n, ms, record, frame, opening, close, raw, action, bonus = map(int, line.split()[1:])
            moves += 1
            if not (moves == n and 0 <= record < len(records) and 0 <= action < 5
                    and opening <= frame < close and previous <= raw <= 65535
                    and ms > last_ms and bonus in (0, 1)):
                raise ValueError(f'Invalid switch trace at {ms} ms')
            if not cycles:
                if first is None or not opening <= first <= frame:
                    raise ValueError('Missing first observed frame')
                sampled += 999 if bonus else close - first + 1
                first = None
            previous, last_ms = raw, ms
            bonuses += bonus
        elif line.startswith('END '):
            footer = tuple(map(int, line.split()[1:]))
    if (not footer or footer[1] != cycles or moves + len(taps) != result['moves']
            or moves != 313 + cycles * 50 or bonuses != 11):
        raise ValueError('Incomplete route')
    raw = footer[0]
    if not previous <= raw <= 65535 or raw // 10 != result['score']:
        raise ValueError('Invalid final score')
    if not cycles and raw > sampled:
        raise ValueError('Check frame model')
    proof = dict(raw=raw, score=raw // 10, maximum_proven=raw // 10 == CAP,
                moves=moves, losses=0, final_record=result['record'],
                final_frame=result['actual_frame'], milliseconds=result['milliseconds'])
    if taps:
        proof.update(extra_taps_ms=taps, total_presses=moves + len(taps))
    if not cycles:
        proof['first_observed_raw'] = sampled
    return proof


def replay(folder, game, rom, records, java, build, level, cycles, phase, delay, prompts, seeks=(), *, timing=None):
    if timing is not None and (timing not in ('early', 'late') or seeks or cycles or not prompts):
        raise ValueError('Input ranges require one pass with hints and no seek schedule')
    binary, classes = build
    raw = folder / (game + '.bin')
    raw.write_bytes(rom)
    cmd = [str(java), '-XX:ActiveProcessorCount=1', '-Xmx48m', '-cp', str(classes),
           'org.hypseus.android.WatchRomRunner', str(binary), str(raw), str(level),
           '0' if timing else '17', str(phase), '0', str(900000 + cycles * 100000)]
    env = dict(os.environ, DL2_CYCLES=str(cycles), DL2_DELAY=str(delay))
    for name in ('DL2_HINTS_OFF', 'DL2_SEEKS_MS', 'DL2_INPUT_TIMING'):
        env.pop(name, None)
    if timing:
        env['DL2_INPUT_TIMING'] = timing
    if seeks:
        env['DL2_SEEKS_MS'] = ','.join(map(str, seeks))
    if not prompts:
        env['DL2_HINTS_OFF'] = '1'
    mode = timing or ('vblank' if seeks else 'on' if prompts else 'off')
    path = folder / f'{game}-{level}-{mode}.trace'
    with path.open('w') as stream:
        process = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=stream, text=True, env=env)
    if process.returncode:
        raise ValueError(f'{game}: replay failed, see {path}')
    result = json.loads(process.stdout.splitlines()[-1])
    trace = path.read_text()
    if tuple(int(line.split()[2]) for line in trace.splitlines() if line.startswith('SEEK ')) != seeks:
        raise ValueError('Replay did not consume the expected seek schedule')
    return verify(result, trace, records, cycles)


def vblank_replay(folder, game, rom, records, java, build):
    result = replay(folder, game, rom, records, java, build, 4, 0, 0, 34, False, VBLANK_SEEKS[game])
    return dict(game=game, level=4, phase=0, delay_ms=34, cycles=0, native_prompts=False,
                clock='vblank', rom_sha256=hashlib.sha256(rom).hexdigest(), **result)


def input_ranges(folder, game, rom, records, java, build):
    """Play each setting twice with the same disc clock and visible guidance."""
    delay = 119 if game == 'lair2_319_euro' else 34
    runs = []
    for level in watch.operator_levels(game):
        pair = {}
        for timing in ('early', 'late'):
            proof = replay(folder, game, rom, records, java, build, level, 0, 0, delay, True,
                           timing=timing)
            if proof['moves'] != 313:
                raise ValueError('Unexpected extra presses in one-pass route')
            pair[timing] = proof
            print(game, level, timing, proof['score'], flush=True)
        runs.append(dict(level=level, **pair))
    return dict(game=game, rom_sha256=hashlib.sha256(rom).hexdigest(), delay_ms=delay, runs=runs)


def check_bound(row):
    if 'polling_upper_raw' in row:
        if row['raw'] > row['polling_upper_raw']:
            raise ValueError('Replay contradicts polling model')
        row['polling_limit_attained'] = row['score'] == row['polling_upper_raw'] // 10


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--roms', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--game', action='append', choices=profiles())
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--input-ranges', action='store_true', help='Compare early and late presses on one pass')
    mode.add_argument('--verify', action='store_true', help='Run full video-less replays sequentially')
    args = parser.parse_args()
    folder = args.output.resolve()
    folder.mkdir(parents=True, exist_ok=True)
    if args.verify or args.input_ranges:
        if not os.getenv('JAVA_HOME') and not shutil.which('javac'):
            parser.error('Set JAVA_HOME or install JDK 17')
        jdk = (Path(os.environ['JAVA_HOME']) if os.getenv('JAVA_HOME')
               else Path(shutil.which('javac')).resolve().parents[1])
        build = watch.build(folder / 'build', jdk, score=True)
    report = []
    for game, profile in profiles().items():
        if args.game and game not in args.game:
            continue
        rom = load(args.roms / (game + '.zip'), profile[0])
        records = inventory(rom, profile)
        if args.input_ranges:
            report.append(input_ranges(folder, game, rom, records, jdk / 'bin/java', build))
            continue
        # US/European 3.19 require the life-loss flag before the retry scan.
        repeatable = not retry_requires_death(rom, profile)
        first = watch.operator_levels(game)[0]
        cases = [(first, True)] if repeatable else [(level, on) for level in (0, 4) for on in (True, False)]
        for level, prompts in cases:
            row = plan(records, level == 4, repeatable, game.endswith('_euro'), prompts)
            phase, delay = (9, 34) if repeatable else (0, 119 if prompts and game.endswith('_euro') else 34)
            row.update(game=game, level=level, phase=phase, delay_ms=delay,
                       native_prompts=prompts and bool(profile[1][6]),
                       rom_sha256=hashlib.sha256(rom).hexdigest())
            if args.verify:
                row.update(replay(folder, game, rom, records, jdk / 'bin/java', build,
                                  level, row['cycles'], phase, delay, prompts))
                check_bound(row)
            report.append(row)
            print(game, level, row, flush=True)
        if args.verify and game in VBLANK_SEEKS:
            report.append(vblank_replay(folder, game, rom, records, jdk / 'bin/java', build))
            print(game, 'vblank', report[-1], flush=True)
    filename = 'one-life-scores.json' if args.verify else 'score-plans.json'
    if args.input_ranges:
        filename = 'input-ranges.json'
    (folder / filename).write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    main()
