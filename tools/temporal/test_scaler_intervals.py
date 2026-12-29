import unittest

from scaler_intervals import Span, join


class ScalerTests(unittest.TestCase):
    def setUp(self):
        # The end wait opens before the begin wait closes. Child frame
        # numbers are deliberately different from the parent.
        self.events = [
            Span(10, 20, 1, 10, 1, "Begin"),
            Span(8, 70, 1, 10, 3, "End"),
            Span(20, 25, 2, 20, 4, "Pre"),
            Span(30, 42, 1, 10, 2, "Mid"),
            Span(43, 48, 1, 10, 2, "Mid"),
            Span(50, 60, 3, 30, 5, "Post"),
        ]

    def test_counts_only_work_and_excludes_split_gap(self):
        self.assertEqual(join([1], self.events), {1: (5, 17, 10)})

    def test_rejects_missing_or_ambiguous_children(self):
        self.assertFalse(join([1], self.events[:-1]))
        self.assertFalse(join([1], self.events + [Span(51, 52, 4, 31, 6, "Post")]))

    def test_rejects_overlap_and_mixed_parent(self):
        for changed in (Span(40, 49, 1, 10, 2, "Mid"),
                        Span(43, 48, 1, 11, 2, "Mid")):
            self.assertFalse(join([1], self.events[:4] + [changed] + self.events[5:]))

    def test_rejects_reused_child(self):
        others = [Span(a, b, 4, 22, e, k) for a, b, _, _, e, k in self.events
                  if k in ("Begin", "Mid", "End")]
        self.assertFalse(join([1, 4], self.events + others))
