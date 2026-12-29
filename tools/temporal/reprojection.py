"""Offline diagnostic for signed pixel motion on pairs of raw luma planes."""

import numpy as np


def compare(previous, current, motion, depth, jitter_delta):
    """Return sample count and mean absolute errors on common bilinear support.

    Motion maps current pixels to previous pixels. Jitter delta is the current
    offset minus the previous offset, in input pixels. Exclude zero reversed
    depth and require every tested displacement to stay within the image.
    """
    previous, current, motion, depth, delta = [
        np.asarray(a, dtype=np.float64)
        for a in (previous, current, motion, depth, jitter_delta)
    ]
    if (previous.ndim != 2 or current.shape != previous.shape
            or depth.shape != current.shape or motion.shape != (*current.shape, 2)
            or delta.shape != (2,) or not all(np.isfinite(a).all()
            for a in (previous, current, motion, depth, delta))):
        raise ValueError("Invalid reprojection inputs")
    height, width = current.shape
    y, x = np.indices(current.shape)
    margin = 2 * np.abs(motion) + np.abs(delta)
    keep = ((depth > 0) & (np.minimum(x, width - 1 - x) > margin[..., 0])
            & (np.minimum(y, height - 1 - y) > margin[..., 1]))
    if not keep.any():
        raise ValueError("No common support")
    x, y = x[keep], y[keep]
    flow, target = motion[keep], current[keep]

    def error(offset):
        u, v = x + offset[:, 0], y + offset[:, 1]
        i, j = u.astype(int), v.astype(int)
        a, b = u - i, v - j
        top = (1 - a) * previous[j, i] + a * previous[j, i + 1]
        bottom = (1 - a) * previous[j + 1, i] + a * previous[j + 1, i + 1]
        return float(np.abs((1 - b) * top + b * bottom - target).mean())

    errors = {name: error(flow * scale - delta) for name, scale in (
        ("unit", 1), ("reverse", -1), ("zero", 0), ("half", .5), ("double", 2))}
    errors["without_jitter"] = error(flow)
    errors["opposite_jitter"] = error(flow + delta)
    return len(x), errors
