# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Synthetic DL2 scoring and witness checks, no ROMs required."""
import json
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

import dl2_scores as scores
import dl2_polling as polling


class ScoresTest(unittest.TestCase):
    def test_input_ranges_cover_all_settings_and_finish_on_one_life(self):
        folder = scores.watch.REPO / 'android/moves/verification/dl2'
        data = json.loads((folder/'input-ranges.json').read_text())
        pins = {r['game']: r['rom_sha256'] for r in json.loads((folder/'one-life-scores.json').read_text())}
        profiles = scores.profiles()
        self.assertCountEqual([p['game'] for p in data], profiles.keys())
        for profile in data:
            game = profile['game']
            self.assertEqual(profile['rom_sha256'], pins[game])
            self.assertEqual([r['level'] for r in profile['runs']], list(scores.watch.operator_levels(game)))
            for row in profile['runs']:
                for timing in ('early', 'late'):
                    run = row[timing]
                    self.assertEqual((run['moves'], run['losses']), (313, 0))
                    self.assertEqual(run['score'], run['raw'] // 10)
                    self.assertEqual(run['final_record'], profiles[game][1][7] - 2)

    @patch.object(scores.subprocess, 'run')
    def test_input_timing_isolated_from_seek_experiments(self, run):
        # Stop before starting the emulator and inspect its complete launch conditions.
        run.side_effect = InterruptedError
        with TemporaryDirectory() as folder, \
             patch.dict(scores.os.environ, DL2_SEEKS_MS='500', DL2_HINTS_OFF='1'):
            for timing in ('early', 'late'):
                with self.assertRaises(InterruptedError):
                    scores.replay(Path(folder), 'lair2', b'', [], 'java', ('lib', 'classes'),
                                  4, 0, 0, 34, True, timing=timing)
                cmd = run.call_args.args[0]
                env = run.call_args.kwargs['env']
                self.assertEqual(cmd[-4:-1], ['0', '0', '0'])
                self.assertNotIn('DL2_SEEKS_MS', env)
                self.assertNotIn('DL2_HINTS_OFF', env)
                self.assertEqual(env['DL2_INPUT_TIMING'], timing)
                self.assertEqual(env['DL2_CYCLES'], '0')

    def test_vblank_replays_exceed_fixed_seek_limits(self):
        path = scores.watch.REPO / 'android/moves/verification/dl2/one-life-scores.json'
        rows = json.loads(path.read_text())
        for game in scores.VBLANK_SEEKS:
            runs = [r for r in rows if r['game'] == game and r['level'] == 4]
            witness, = [r for r in runs if r.get('clock') == 'vblank']
            self.assertEqual((witness['moves'], witness['losses'], witness['cycles']), (313, 0, 0))
            self.assertEqual(witness['score'], witness['raw'] // 10)
            self.assertGreater(witness['score'], max(r['polling_upper_raw'] // 10 for r in runs
                                                     if 'polling_upper_raw' in r))
            self.assertFalse(witness['maximum_proven'])

    def test_tick_rounding(self):
        for phase in range(0, 1000, 5):
            for offset in (-4, -3, 4):
                for frame in (1, 19, 539, 899, 1392):
                    k = polling.first_tick(frame, phase, offset)
                    self.assertLess(polling.reported(k - 1, phase, offset), frame)
                    self.assertGreaterEqual(polling.reported(k, phase, offset), frame)

    def test_previous_window_blocks_next_input(self):
        # The second move opens exactly when the first one closes.
        pair = ((39, 94, 83), (94, 136, 118))
        self.assertEqual(polling.minimum_loss(pair, True, False), 11)
        self.assertEqual(polling.minimum_loss(pair, False, False), 4)

    def test_model_limit_is_separate_from_display_limit(self):
        row = dict(polling_upper_raw=16647, raw=16642, score=1664, maximum_proven=False)
        scores.check_bound(row)
        self.assertTrue(row['polling_limit_attained'])
        self.assertFalse(row['maximum_proven'])
        with self.assertRaises(ValueError):
            scores.check_bound(dict(row, raw=16648))

    def test_counter_and_cue(self):
        record = (1, 7, 0, 0, 100, 110, 120, 6, 1)
        treasure = (4, 1, 0, 0, 0, 0, 0, 6, 2)
        self.assertEqual(scores.stage_value([record, treasure], 6, 12, False), (21, 1, 1, 13))
        self.assertEqual(scores.stage_value([record], 6, 12, True), (49, 1, 0, 13))
        self.assertEqual(scores.stage_value([record], 6, 50, False), (11, 1, 0, 26))
        self.assertEqual(scores.stage_value([record], 6, 99, False), (12, 1, 0, 74))

    def test_all_revisions(self):
        self.assertEqual(len(scores.profiles()), 9)
        for profile in scores.profiles().values():
            with self.assertRaises(ValueError):
                scores.inventory(bytes(65536), profile)

    def test_require_surviving_finish(self):
        records = [(5, 3, 100, 110)] * 2
        result = dict(complete=True, no_life_loss=True, losses=0, lives=3, record=0,
                      actual_frame=111, moves=313, milliseconds=700000, score=1200)
        trace = ''.join(f'F 100\nD {i} {i*17} 0 101 100 108 {i} 3 {int(i<=11)}\n'
                        for i in range(1, 314)) + 'END 12000 0\n'
        self.assertFalse(scores.verify(result, trace, records, 0)['maximum_proven'])
        for change in (dict(complete=False), dict(lives=2), dict(losses=1),
                       dict(no_life_loss=False), dict(actual_frame=99), dict(score=6553)):
            with self.assertRaises(ValueError):
                scores.verify(dict(result, **change), trace, records, 0)
        for bad in (trace.replace(' 101 ', ' 108 '), trace.replace('END', 'FAIL'),
                    trace.replace('12000', '65536'), trace.replace('D 3 ', 'D 4 ')):
            with self.assertRaises(ValueError):
                scores.verify(result, bad, records, 0)


if __name__ == '__main__':
    unittest.main()
