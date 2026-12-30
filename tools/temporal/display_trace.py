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
