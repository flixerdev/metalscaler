import unittest
from display_trace import direct_intervals


class DisplayTrace(unittest.TestCase):
    def setUp(self):
        self.trace = dict(
            requests=[(1, 21, 8), (11, 22, 8), (21, 23, 9)],
            frames={21: {1}, 22: {2}, 23: {3}},
            displays=[(5, 10, 1, 8), (15, 10, 2, 8)],
            handlers=[(6, 51, 2), (16, 52, 2)])

    def test_surface_reuse(self):
        self.assertEqual(direct_intervals(**self.trace), [(5, 21), (15, 22)])

    def test_reject_ambiguous_streams(self):
        for change in (
                dict(frames={21: {1, 2}, 22: {2}, 23: {3}}),
                dict(frames={21: {1}, 22: {1}, 23: {3}}),
                dict(displays=[(5, 10, 1, 8), (15, 10, 2, 9)]),
                dict(displays=[(5, 9, 1, 8), (15, 10, 2, 8)]),
                dict(handlers=[(6, 51, 2), (16, 52, 3)]),
                dict(handlers=[(6, 51, 2), (16, 51, 2)]),
                dict(requests=[(1, 21, 8), (11, 22, 8), (14, 23, 9)])):
            with self.subTest(change=change), self.assertRaises(ValueError):
                direct_intervals(**{**self.trace, **change})

    def test_diagnostic_windows_preserve_failed_intervals(self):
        from display_trace import diagnostic_windows
        trace = dict(requests=[(1,21,8),(11,22,8),(21,23,9),(31,24,8)],
                     frames={21:{1},22:{2},23:{3},24:{4}},
                     displays=[(5,10,1,8),(15,10,2,8),(25,10,3,9),(35,10,4,8)],
                     handlers=[(6,51,2),(16,52,3),(26,53,2),(36,54,2)])
        self.assertEqual(diagnostic_windows(**trace), [(0,1),(2,4)])
        with self.assertRaises(ValueError):
            direct_intervals(**trace)
        trace['frames'][24] = {1}
        with self.assertRaises(ValueError):
            diagnostic_windows(**trace)
