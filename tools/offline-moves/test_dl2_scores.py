# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Synthetic DL2 scoring and witness checks, no ROMs required."""
import unittest

import dl2_scores as scores
import dl2_polling as polling


class ScoresTest(unittest.TestCase):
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
