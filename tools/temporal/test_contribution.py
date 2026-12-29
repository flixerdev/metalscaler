import unittest

import numpy as np

import contribution


class ContributionTests(unittest.TestCase):
    def test_partial_overwrite_and_restore(self):
        zero = np.zeros((2, 4, 4), dtype=np.uint8)
        scene = zero.copy()
        scene[:, :, 0] = 100
        overlay = scene.copy()
        overlay[1, 2, 3] = 255
        changes = contribution.measure([zero, scene, overlay, scene, scene], scene)
        self.assertEqual(changes, [
            (8, 8, 0, (0, 0, 4, 2)),
            (1, 0, 1, (2, 1, 3, 2)),
            (1, 0, 1, (2, 1, 3, 2)),
            (0, 0, 0, None),
        ])

    def test_reject_incomplete_or_unmatched_endpoint(self):
        frame = np.ones((2, 4, 4), dtype=np.uint8)
        for sequence in ([frame], [frame, frame[:1]], [frame, frame * 0],
                         [frame.astype(float), frame]):
            with self.assertRaises(ValueError):
                contribution.measure(sequence, frame)


class PlaybackTests(unittest.TestCase):
    def test_require_complete_distinct_recordings(self):
        image = np.zeros((1, 1, 4), dtype=np.uint8)
        scene = image + 20
        self.assertEqual(
            contribution.measure_draws([(1, image), (2, scene)], scene, scene, 2)[0][0],
            1,
        )
        for samples in ([(1, image)], [(1, image), (1, scene)], [(0, image), (2, scene)]):
            with self.assertRaises(ValueError):
                contribution.measure_draws(samples, scene, scene, 2)
        with self.assertRaises(ValueError):
            contribution.measure_draws([(1, image), (2, scene)], image, scene, 2)

    def test_reject_same_values_in_different_format(self):
        image = np.zeros((2, 1, 4), dtype=np.uint8)
        with self.assertRaises(ValueError):
            contribution.measure_draws([(1, image), (2, image.astype(float))], image, image, 2)
