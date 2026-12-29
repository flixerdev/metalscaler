# FG1 drawable acquisition · 28 December 2026

Keep the 1 ms reserve and the existing game host. Delaying real drawable acquisition until after interpolation delivered one additional midpoint across two runs. Both delayed runs missed the spacing target. The results support keeping a single presentation owner while investigating the timing of the final request.

## Standalone control

The [previous presentation study](fg3-phase-2026-12-27.md) established the four-tick translation workload. This run used the same M4, 144 Hz display, three-drawable layer, 1920 × 1080 input and native MetalFX interpolation. All four sequences started on a fresh display-link anchor. Each reset history, seeded one real frame and attempted 59 midpoints. The outer sequences acquired the real drawable before upload. The middle sequences waited for interpolation to finish before acquiring it. A single producer checked the 1 ms reserve before optional acquisition and rechecked the deadline after drawing. When a pair missed its deadline, the producer kept the real request and respected any pending real target.

Metal System Trace matched all 471 measured requests to unique, ordered surface swaps and positive drawable callbacks after 24 warm-up presents. The callback-to-swap offset spread was 0.626 µs. All 240 real frames and 231 generated frames appeared in order. Each midpoint fell between its two real frames. All four drains finished within 8.70 ms. The final midpoint matched the archived readback byte for byte. The trace measures composition on this display. Physical scanout and input latency remain unmeasured.

| Run | Acquisition | Midpoints | Early / late skips | Real / combined FPS | Combined P95 | Spacing P95 | Real delay P95 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | Early | 56/59 | 2 / 1 | 34.75 / 67.73 | 20.876 | 6.959 | 34.283 |
| 2 | Delayed | 58/59 | 0 / 1 | 35.33 / 70.06 | 20.876 | 6.959 | 34.875 |
| 3 | Delayed | 58/59 | 0 / 1 | 35.48 / 70.35 | 20.875 | 6.958 | 34.284 |
| 4 | Early | 59/59 | 0 / 0 | 35.78 / 71.55 | 20.875 | 6.959 | 34.282 |

Times are milliseconds over all 60 samples. Real delay starts before upload in both configurations. Spacing is the absolute error from the midpoint of the surrounding real swaps. The observed swap interval was about 6.958 ms. The delayed runs reached 116/118 against 115/118 for early acquisition. The [archived 1 ms reference](fg-metalfx-presentation.md) reached 111/118 with a different starting phase. Its real delay P95 was 40.72 and 43.14 ms. The new early controls also improved on those numbers, so the comparison cannot attribute the difference to acquisition order.

| Run | Real wait P95 | Generated wait P95 | Interpolation GPU P50 / P95 |
| --- | ---: | ---: | ---: |
| 1 | 0.086 | 0.075 | 5.603 / 7.451 |
| 2 | 0.068 | 0.022 | 5.593 / 7.222 |
| 3 | 0.059 | 0.019 | 5.941 / 7.123 |
| 4 | 0.041 | 0.029 | 5.859 / 6.802 |

Acquisition waits cover the full sequence. GPU times use the union of active interpolation intervals for samples 11–60. The largest real wait was 0.108 ms and the largest optional wait was 0.279 ms. This run had little drawable pressure. The delayed runs had slightly higher real-delay P95 than either early run. All generated requests reached Core Animation before their targets, yet swaps often arrived one or two ticks later. The next comparison should hold acquisition fixed and test the effect of request lead on spacing under controlled drawable pressure.

## Request lead and display phase · December 29, 2026

A second analysis joined the original 471 requests and 459 older reference requests to ordered swaps. The two delayed runs retained all 116 generated samples for the pooled spacing P95 of 6.959 ms. Three followed an immediate real frame with no scheduled target. Excluding only those three from the phase comparison left 113 pairs.

For each scheduled midpoint, locate the first logged display-link timestamp after the requested target. Measure the time from the Core Animation client request to that timestamp in refresh periods. This is a phase reference. Core Animation’s actual admission deadline is unknown.

| Archived 1 ms reserve | Generated swaps after that reference with under one period of lead | With at least one period |
| --- | ---: | ---: |
| Delayed acquisition | 16/16 | 5/97 |
| Early acquisition | 30/30 | 1/82 |
| Older early reference | 30/36 | 20/67 |

Of the 113 delayed pairs, 75 had two refresh intervals on each side of the midpoint. Another 30 had three before and one after. In 18 of those 30, the generated swap trailed the reference by one tick. In the other 12 it hit the reference while both surrounding real swaps preceded their targets by 0.017–0.492 ms. Starting earlier might help the first group and leave the second unchanged.

All 30 uneven three-plus-one pairs had zero earlier unswapped requests at optional acquisition. The maximum optional wait across the 113 was 0.028 ms. An outstanding request is only a pressure indicator. It cannot count retained drawables. The measured period was 6.958419 ms. Using the fixed 1/144 second clock would accumulate about 3.30 ms of phase error over 59 uninterrupted four-tick intervals. Skips can reset the origin. These observations do not justify a new admission threshold.

### Prepared comparison

The compiled standalone probe uses delayed acquisition throughout. Four 60-sample runs start work 0, 2, 2 and 0 ms early. The three-drawable layer, single owner, 1 ms reserve, nominal targets and real-frame fallback remain fixed. Measure achieved request lead, phase, spacing, real delay, skips, outstanding requests, GPU work and drain. Require complete request, swap and callback joins. Reject a change that only shifts pressure or adds real delay.

The remote main display reported 60 Hz. The comparison requires the archived 144 Hz configuration, so the display settings stayed unchanged and no new timing run was made.
