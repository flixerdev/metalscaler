import unittest
import numpy as np

from reprojection import compare


class MotionTests(unittest.TestCase):
    def setUp(self):
        self.old = np.random.default_rng(42).random((40, 60))
        self.vector = np.zeros((*self.old.shape, 2))
        self.depth = np.ones_like(self.old)

    def test_signed_current_to_previous_and_jitter(self):
        self.vector[:] = (2.5, -1.5)
        now = np.roll(self.old, (2, -2), axis=(0, 1))
        count, errors = compare(self.old, now, self.vector, self.depth, (.5, .5))
        self.assertGreater(count, 1000)
        self.assertEqual(errors['unit'], 0)
        self.assertTrue(all(v > 0 for k, v in errors.items() if k != 'unit'))

    def test_stationary_is_tie(self):
        _, errors = compare(self.old, self.old, self.vector, self.depth, (0, 0))
        self.assertEqual(set(errors.values()), {0})

    def test_no_shared_support_or_nonfinite(self):
        for depth in (self.depth * 0, self.depth * np.nan):
            with self.assertRaises(ValueError):
                compare(self.old, self.old, self.vector, depth, (0, 0))
        with self.assertRaises(ValueError):
            compare(self.old, self.old, self.vector + 500, self.depth, (0, 0))
