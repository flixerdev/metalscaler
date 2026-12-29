"""Join PID-filtered active intervals from a Metal System Trace.

Use one time unit throughout. Parent IDs may come from present requests or
display events. The join itself makes no claim about display delivery.
"""
from collections import Counter, defaultdict
from typing import NamedTuple


class Span(NamedTuple):
    start: int
    end: int
    frame: int
    command: int
    encoder: int
    stage: str


def join(frames, spans):
    """Return unique frame -> (pre, mid, post) active durations, omitting ambiguity."""
    groups = defaultdict(list)
    for span in spans:
        if span.end <= span.start:
            raise ValueError("invalid active interval")
        groups[span.stage].append(span)
    matches = {}
    uses = Counter()
    for frame, count in Counter(frames).items():
        if count != 1:
            raise ValueError("duplicate parent frame")
        begin = [s for s in groups["Begin"] if s.frame == frame]
        end = [s for s in groups["End"] if s.frame == frame]
        mid = sorted(s for s in groups["Mid"] if s.frame == frame)
        if len(begin) != 1 or len(end) != 1 or not mid:
            continue
        left, right = begin[0], end[0]
        # Encoder order is fixed. Wait intervals can overlap on the GPU.
        if not (left.command == right.command == mid[0].command
                and left.encoder < mid[0].encoder < right.encoder
                and right.start <= mid[-1].end):
            continue
        if any((s.command, s.encoder) != (left.command, mid[0].encoder) for s in mid):
            continue
        if any(a.end > b.start for a, b in zip(mid, mid[1:])):
            continue
        pre = [s for s in groups["Pre"] if left.end <= s.start and s.end <= mid[0].start]
        post = [s for s in groups["Post"] if mid[-1].end <= s.start and s.end <= right.end]
        if len(pre) != 1 or len(post) != 1:
            continue
        keys = [(s.command, s.encoder) for s in (pre[0], mid[0], post[0])]
        uses.update(keys)
        durations = tuple(sum(s.end - s.start for s in stage) for stage in (pre, mid, post))
        matches[frame] = (keys, durations)
    return {f: times for f, (keys, times) in matches.items()
            if all(uses[key] == 1 for key in keys)}
