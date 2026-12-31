"""Bounded Odyssey diagnostic. Never infer a drawable from arrival order."""
from typing import NamedTuple

from delivery import Delivery, confirmed_swaps, delivered
from display_trace import direct_intervals


class Consumer(NamedTuple):
    generation: int
    epoch: int
    serial: int
    resource: int
    stamp: int
    choice: int  # GPU consumer's second render target, 1 native or 2 reconstructed
    ticket: int
    flags: int
    groups: int


class Present(NamedTuple):
    pid: int
    generation: int
    epoch: int
    serial: int
    resource: int
    drawable: int
    seconds: float
    status: int  # completed Metal command buffer


class Write(NamedTuple):
    pid: int
    command: int
    submission: int
    surface: int
    frame: int
    generation: int
    epoch: int
    drawable: int


def anomalies(requests, frames, displays, handlers):
    """Report unmatched request indices and bad buckets without repairing them."""
    shown = {(frame, surface) for _, _, frame, surface in displays}
    interior, tail, bad = [], [], []
    for i, (start, command, surface) in enumerate(requests):
        ids = frames.get(command, set())
        if len(ids) != 1 or (next(iter(ids)), surface) not in shown:
            (tail if displays and start > displays[-1][0] else interior).append(i)
    for i, (start, length, _, _) in enumerate(displays):
        events = [h for h in handlers if start <= h[0] < start+length]
        if len(events) != 1 or events[0][2] != 2 or events[0][1] <= 0:
            bad.append((i, events))
    return interior, tail, bad


def attribute(*, pid, generation, requests, frames, displays, handlers, consumers, presents, writes):
    """One bounded run, one PID, one terminal swapchain lifetime. No tail."""
    n = len(requests)
    if pid <= 0 or not 0 < n <= 4800 or any(len(rows) != n for rows in
            (displays, handlers, consumers, presents, writes)):
        raise ValueError("Incomplete diagnostic stream")
    direct_intervals(requests, frames, displays, handlers)
    submitted, shown, callbacks, choices = [], [], {}, []
    submissions = set()
    for i, (q, d, c, p, w) in enumerate(zip(requests, displays, consumers, presents, writes)):
        start, command, surface = q
        if (min(c.serial, c.resource, w.submission) <= 0 or
                (i and (c.serial != consumers[i-1].serial+1 or
                        c.epoch != consumers[i-1].epoch+1 or c.resource != consumers[0].resource)) or
                c.generation != generation or c.stamp != c.epoch or
                c.ticket not in (0, c.epoch) or c.flags < 0 or c.groups < 0 or
                (not c.ticket and (c.flags or c.groups)) or
                (c.ticket and (c.groups != 16200 or c.flags not in (0, 2, 4)))):
            raise ValueError("Invalid or stale GPU consumer evidence")
        expected = 2 if c.ticket and not c.flags else 1
        if c.choice != expected:
            raise ValueError("Consumer disagrees with GPU ticket")
        if (p[:5] != (pid, generation, c.epoch, c.serial, c.resource) or p.status != 4 or
                w != Write(pid, command, w.submission, surface, d[2], generation, c.epoch, p.drawable)
                or w.submission in submissions or p.drawable in callbacks):
            raise ValueError("Ambiguous command, submission or drawable")
        submissions.add(w.submission)
        submitted.append((start, surface, p.drawable))
        shown.append((d[0], surface))
        callbacks[p.drawable] = p.seconds
        source = 'native' if c.choice == 1 else 'reconstructed'
        choices.append(Delivery(generation, c.epoch, p.drawable, source))
    swaps = confirmed_swaps(submitted, shown, handlers, callbacks, generation=generation)
    return delivered(choices, swaps, generation=generation)


def verify_pixels(source, composite, final, native, hud):
    """Tightly packed RGBA8 from one epoch, before presenter gamma conversion."""
    n = len(final)
    if not n or n % 4 or any(len(x) != n for x in (composite, native, hud)):
        raise ValueError("Incomplete pixel controls")
    if composite != final or final[3::4] != native[3::4]:
        raise ValueError("Final target or alpha differs")
    if source == 'native':
        if final != native:
            raise ValueError("Inexact native fallback")
    elif source != 'reconstructed' or final == native:
        raise ValueError("Indistinguishable reconstruction")
    opaque = False
    for i in range(3, n, 4):
        if hud[i] == 255:
            opaque = True
            if final[i-3:i] != native[i-3:i]:
                raise ValueError("Opaque HUD changed")
    if not opaque:
        raise ValueError("No opaque HUD control")
