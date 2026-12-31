"""One fixed native / temporal / native diagnostic. No direct display claim."""
import math
import statistics
import sys
from pathlib import Path
from command_trace import records


def stats(times):
    if len(times) < 2 or not all(math.isfinite(x) and x >= 0 for x in times):
        raise ValueError("Invalid clock")
    ms = sorted(1000*(b-a) for a, b in zip(times, times[1:]))
    if ms[0] <= 0:
        raise ValueError("Clock regressed")
    n = len(ms)
    med = statistics.median(ms)
    return dict(average=1000/statistics.mean(ms), median_fps=1000/med,
                slowest_1pct_fps=1000/statistics.mean(ms[-math.ceil(n/100):]),
                p50_ms=med, p95_ms=ms[math.ceil(n*.95)-1], p99_ms=ms[math.ceil(n*.99)-1],
                over_33ms=sum(x > 1000/30 for x in ms))


def phases(rows):
    if len(rows) != 2880:
        raise ValueError("Incomplete run")
    for i, (e, mode, tick, hz) in enumerate(rows):
        if (e != rows[0][0]+i or mode != (2 if 720 <= i < 2160 else 1)
                or hz != rows[0][3] or hz <= 0 or tick <= 0 or (i and tick <= rows[i-1][2])):
            raise ValueError("Wrong phase, epoch or clock")
    return rows[120:720], rows[840:2160], rows[2280:]


def callback_time(seconds):
    if not math.isfinite(seconds) or seconds < 0:
        raise ValueError("Invalid drawable timestamp")
    return seconds


def report(path):
    pid = int((path/'host.pid').read_text())
    lines = (path/'ReShade.log').read_text(errors='replace').splitlines()
    rows = [tuple(map(int, x.split('PAIR09 ')[1].split())) for x in lines if 'PAIR09 ' in x]
    windows = phases(rows)
    with (path/'steam.log').open(errors='replace') as f:
        data = records((x for group in (lines, f) for x in group if 'MS31 ' in x), pid)
    gen = rows[0][0]
    times = {}
    seen = set()
    native = set()
    if len(data) != len(rows):
        raise ValueError("Incomplete identities")
    for i, (e, mode, _, _) in enumerate(rows):
        r = data[gen,e]
        s, resource, d = r['request']
        if not i:
            first, target = s, resource
        if (min(s, resource, d) <= 0 or s != first+i or resource != target or d in seen
                or r['complete'] != (d, 4) or r['shown'][0] != d):
            raise ValueError("Inconsistent drawable")
        seen.add(d)
        times[e] = callback_time(r['shown'][1])
        if mode == 2:
            c = r['consumer']
            if (c[:5] != (gen,e,s,resource,e) or c[5:] not in
                    [(1,0,0,0),(2,e,0,16200),(1,e,2,16200),(1,e,4,16200)]):
                raise ValueError("Invalid temporal selection")
            if c.choice == 1:
                native.add(e)
        elif 'consumer' in r:
            raise ValueError("Replacement during native control")
    print("Temporal-phase native selections including warmup", len(native))
    for label, window in zip(('A1', 'B', 'A2'), windows):
        callbacks = [times[e] for e, *_ in window]
        print(label, len(window), 'fallback', sum(e in native for e,*_ in window),
              'positive callbacks', sum(t > 0 for t in callbacks))
        for name, ticks in [('present-hook', [t/hz for _,_,t,hz in window]),
                            ('presentedTime', callbacks)]:
            if name == 'presentedTime' and not all(t > 0 for t in ticks):
                print(name, 'incomplete')
                continue
            print(name, {k:round(v,3) for k,v in stats(ticks).items()})


if __name__ == '__main__':
    report(Path(sys.argv[1]))
