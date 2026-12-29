"""Measure changes between ordered RGBA8 snapshots of one target.

The caller must verify resource generation and playback order independently.
Equal intervals cannot distinguish identical writes from zero coverage.
"""

import numpy as np


def measure(snapshots, final):
    """Return changed, RGB, alpha pixel counts and half-open bounds per interval."""
    if len(snapshots) < 2 or final.ndim != 3 or final.shape[-1] != 4 or not final.size:
        raise ValueError("need a nonempty RGBA target and at least one interval")
    if final.dtype != np.uint8 or any(
        image.shape != final.shape or image.dtype != final.dtype for image in snapshots
    ):
        raise ValueError("mismatched RGBA8 planes")
    if not np.array_equal(snapshots[-1], final):
        raise ValueError("unexplained change after last snapshot")

    result = []
    for before, after in zip(snapshots, snapshots[1:]):
        delta = before != after
        rgb = delta[:, :, :3].any(axis=2)
        alpha = delta[:, :, 3]
        changed = rgb | alpha
        bounds = None
        if changed.any():
            rows = np.flatnonzero(changed.any(axis=1))
            cols = np.flatnonzero(changed.any(axis=0))
            bounds = tuple(map(int, (cols[0], rows[0], cols[-1] + 1, rows[-1] + 1)))
        result.append((int(changed.sum()), int(rgb.sum()), int(alpha.sum()), bounds))
    return result


def measure_draws(samples, list_end, final, expected_count):
    """Measure one deferred draw followed by immediate draws in playback order.

    Each sample is a positive recording slot and the image before that draw.
    The independent list-end sample must agree with the first immediate input.
    """
    if len(samples) != expected_count or expected_count < 2:
        raise ValueError("incomplete draw sequence")
    slots, images = zip(*samples)
    if min(slots) <= 0 or len(set(slots)) != expected_count:
        raise ValueError("missing or replayed recording slot")
    if images[1].dtype != list_end.dtype or not np.array_equal(list_end, images[1]):
        raise ValueError("unexplained change between deferred and immediate work")
    return measure([images[0], list_end, *images[2:], final], final)
