"""Audit one uninterrupted presentation stream on one display.

The caller filters to a single PID and swapchain, removes trace warmup, and
collapses repeated intervals for the same displayed frame. All trace times
are nanoseconds. Callback presentation times are in host seconds.
"""
from math import isfinite
from typing import NamedTuple


class Delivery(NamedTuple):
    generation: int
    epoch: int
    presentation: int
    source: str


def confirmed_swaps(requests, intervals, handlers, callbacks, *, generation):
    """Match ordered direct presents using surface, drawable and clock checks.

    requests: (request_ns, surface, drawable) in application submission order
    intervals: (display_ns, surface) from displayed surface intervals
    handlers: (handler_ns, drawable, status) in trace order
    callbacks: drawable -> presentedTime from that drawable's callback

    The application must supply the request-to-drawable association. Surface
    numbers are reused. The time tolerances are specific to the lab control.
    """
    if generation <= 0 or not intervals or not (
            len(requests) == len(intervals) == len(handlers) == len(callbacks)):
        raise ValueError("Incomplete display evidence")
    swaps = []
    offsets = []
    seen = set()
    for request, interval, handler in zip(requests, intervals, handlers):
        start, surface, key = request
        time, shown = interval
        end, drawable, status = handler
        presented = callbacks.get(key, 0)
        if (key <= 0 or key in seen or key != drawable or status != 2 or
                surface != shown or not 0 <= start < time or
                not 0 <= end - time < 6_000_000 or
                not isfinite(presented) or presented <= 0 or
                (swaps and time <= swaps[-1][2])):
            raise ValueError("Ambiguous display association")
        offsets.append(presented - time / 1e9)
        swaps.append((generation, key, time))
        seen.add(key)
    if max(offsets) - min(offsets) > 0.00001:
        raise ValueError("Display and callback clocks disagree")
    return swaps


def delivered(choices, swaps, *, generation):
    """Require one verified consumer choice per confirmed presentation.

    Use the GPU composition decision. Never substitute a producer receipt.
    An incomplete stream cannot establish displayed reconstruction throughput.
    """
    selected = {}
    for c in choices:
        if c.generation != generation:
            continue
        if (c.presentation in selected or c.epoch <= 0 or c.presentation <= 0 or
                c.source not in ("native", "reconstructed")):
            raise ValueError("Missing or ambiguous composition")
        selected[c.presentation] = c
    result = []
    for gen, key, time in swaps:
        if gen != generation:
            continue
        c = selected.pop(key, None)
        if (c is None or not isfinite(time) or time <= 0 or
                (result and (time <= result[-1][0] or c.epoch <= result[-1][1]))):
            raise ValueError("Missing or reordered presentation")
        result.append((time, c.epoch, c.source))
    if generation <= 0 or selected or not result:
        raise ValueError("Incomplete composition evidence")
    return result
