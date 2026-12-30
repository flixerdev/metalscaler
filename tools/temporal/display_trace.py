"""Direct display evidence for a single PID and display in Metal System Trace."""


def direct_intervals(requests, frames, displays, handlers):
    """Match (ns, command, surface) to (ns, duration, frame, surface).

    Frames maps command IDs to GPU frame numbers. Handlers are (ns, drawable,
    status) and corroborate the stream only. Allow a short tail at trace end.
    """
    count = len(displays)
    if not count or not count <= len(handlers) <= len(requests) <= count + 2:
        raise ValueError("Incomplete direct display trace")
    commands, keys = set(), set()
    matches = []
    end = 0
    for i, (start, command, surface) in enumerate(requests):
        numbers = frames.get(command, set())
        if (len(numbers) != 1 or command in commands or min(start, command, surface) <= 0
                or (i and start <= requests[i-1][0])):
            raise ValueError("Missing or ambiguous present command")
        commands.add(command)
        key = (next(iter(numbers)), surface)
        if key in keys or key[0] <= 0:
            raise ValueError("Reused frame and surface pair")
        keys.add(key)
        if i >= count:
            if start <= displays[-1][0]:
                raise ValueError("Unexplained request within displayed interval")
            continue
        time, duration, frame, shown = displays[i]
        if (key != (frame, shown) or start >= time or duration <= 0 or
                (i and time != end) or (i+1 < len(requests) and requests[i+1][0] <= time)):
            raise ValueError("Unmatched or discontinuous display")
        end = time + duration
        matches.append((time, command))
    seen = set()
    for i, (time, drawable, status) in enumerate(handlers):
        if (status != 2 or drawable <= 0 or drawable in seen or
                (i and time <= handlers[i-1][0]) or
                (i < count and not displays[i][0] <= time < displays[i][0]+displays[i][1]) or
                (i >= count and time <= displays[-1][0])):
            raise ValueError("Inconsistent presentation handlers")
        seen.add(drawable)
    return matches


def diagnostic_windows(requests, frames, displays, handlers):
    """Return half-open index ranges for local controls only, never a benchmark.

    Require unique global command/frame/surface associations. Split at every
    interval with an extra request or inconsistent handler evidence. Keep the
    full-stream acceptance test independent of these diagnostic ranges.
    """
    lookup = {}
    seen = set()
    for i, (start, command, surface) in enumerate(requests):
        numbers = frames.get(command, set())
        if len(numbers) != 1 or command in seen or (i and start <= requests[i-1][0]):
            raise ValueError("Ambiguous command stream")
        key = (next(iter(numbers)), surface)
        if key in lookup:
            raise ValueError("Reused frame and surface pair")
        lookup[key] = i
        seen.add(command)
    if len({h[1] for h in handlers}) != len(handlers):
        raise ValueError("Duplicate handler")
    if any(a[0] >= b[0] for a, b in zip(handlers, handlers[1:])):
        raise ValueError("Unordered handlers")
    windows = []
    previous = -1
    for i, (time, duration, frame, surface) in enumerate(displays):
        index = lookup.get((frame, surface), -1)
        if index <= previous or requests[index][0] >= time or duration <= 0:
            raise ValueError("Missing or reordered display")
        previous = index
        if i and sum(displays[i-1][:2]) != time:
            raise ValueError("Discontinuous display")
        lower = displays[i-1][0] if i else 0
        if requests[index][0] <= lower or (index and requests[index-1][0] > lower):
            continue
        if index+1 < len(requests) and requests[index+1][0] <= time:
            continue
        events = [h for h in handlers if time <= h[0] < time+duration]
        if len(events) != 1 or events[0][2] != 2 or events[0][1] <= 0:
            continue
        if windows and windows[-1][1] == i:
            windows[-1] = (windows[-1][0], i+1)
        else:
            windows.append((i, i+1))
    return windows
