import unittest

from delivery import Delivery, confirmed_swaps, delivered


class DeliveryTests(unittest.TestCase):
    def setUp(self):
        self.trace = dict(requests=[(1, 8, 41), (21, 8, 42)],
                          intervals=[(10, 8), (30, 8)],
                          handlers=[(12, 41, 2), (32, 42, 2)],
                          callbacks={41: 5.000000010, 42: 5.000000030}, generation=1)
        self.rows = [Delivery(1, 7, 41, "reconstructed"), Delivery(1, 8, 42, "native")]

    def test_surface_reuse_and_generation_isolation(self):
        swaps = confirmed_swaps(**self.trace)
        rows = self.rows + [Delivery(2, 1, 41, "native")]
        self.assertEqual(delivered(rows, swaps, generation=1),
                         [(10, 7, "reconstructed"), (30, 8, "native")])

    def test_missing_or_unconfirmed_display(self):
        for change in (dict(intervals=[]), dict(intervals=[(10, 7), (30, 8)]),
                       dict(handlers=[(12, 41, 3), (32, 42, 2)]),
                       dict(handlers=[(12, 42, 2), (32, 41, 2)]),
                       dict(callbacks={41: 5, 42: 6}), dict(callbacks={41: 5, 42: float("nan")})):
            with self.subTest(change=change), self.assertRaises(ValueError):
                confirmed_swaps(**{**self.trace, **change})

    def test_incomplete_or_reordered_selection(self):
        swaps = confirmed_swaps(**self.trace)
        for rows in (self.rows[:1], self.rows * 2,
                     [self.rows[0]._replace(source="accepted"), self.rows[1]],
                     [self.rows[0]._replace(epoch=9), self.rows[1]]):
            with self.subTest(rows=rows), self.assertRaises(ValueError):
                delivered(rows, swaps, generation=1)
