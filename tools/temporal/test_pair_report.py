import unittest
from pair_report import stats, phases


class TestPair(unittest.TestCase):
    def test_stats(self):
        result = stats([x * 0.02 for x in range(601)])
        self.assertAlmostEqual(result['average'], 50)
        self.assertAlmostEqual(result['p99_ms'], 20)
        self.assertAlmostEqual(result['slowest_1pct_fps'], 50)
        for times in ([1], [1, 0], [1, 1], [1, float('nan')]):
            with self.assertRaises(ValueError):
                stats(times)

    def test_schedule(self):
        rows = [(i+1, 2 if 720 <= i < 2160 else 1, i+10, 1000) for i in range(2880)]
        self.assertEqual(list(map(len, phases(rows))), [600, 1320, 600])
        for bad in (rows[:-1], rows[:721] + [rows[720]] + rows[722:],
                    rows[:720] + [(721, 1, 730, 1000)] + rows[721:]):
            with self.assertRaises(ValueError):
                phases(bad)

    def test_only_zero_means_missing_callback(self):
        from pair_report import callback_time
        self.assertEqual(callback_time(0.0), 0.0)
        self.assertEqual(callback_time(1.25), 1.25)
        for t in (-1.0, float('inf'), float('-inf'), float('nan')):
            with self.assertRaises(ValueError):
                callback_time(t)
