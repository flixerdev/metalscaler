# Coordinated presentation on Metal · 26 December 2026

**Decision.** A single presenter can order real and synthetic frames without waiting for the previous real display callback. A short standalone run improved combined P95 at the cost of roughly 13 ms of additional real-frame delay. The spacing was uneven and the run covered steady load only. Keep the Odyssey integration and MetalFX retest gated.

## What changed between FG1 and FG3

FG1 acquired the second drawable synchronously for a valid pair, encoded both outputs on the existing queue and dispatched presentation to a serial queue after GPU completion. It presented the midpoint immediately, waited 31/64 of the measured hook interval, then presented the real frame. The three-drawable pool exerted backpressure. This put the delay on the real frame and could hold subsequent requests behind it. The [original direct display audit](odyssey-fg-pacing.md) matched 142 real and 139 generated displays in 4.76 s. Combined interval P95 was 29.62 ms. That camera turn and the later stationary view are different workloads.

FG3 moved optional acquisition to a worker and allowed one reservation through completion and the required display callbacks. Admission required a spare, consecutive encoded history, a positive display time for exactly the preceding real frame and a submission before that display plus half the current hook interval. Completion checked the same midpoint deadline again. On a successful pair, the host would request the midpoint immediately and schedule the real at the previous display plus one interval. A rejected pair could release its spare and immediately start another prefetch. The reservation limit did little to limit speculative holding.

DXMT acquires the real drawable before encoding the final blit. Its frame accounting and GPU retirement can advance ahead of display. The critical change was making the previous real display a prerequisite of the next submission. The [FG3 live report](odyssey-fg-pacing.md) records zero generated requests across 4,154 eligible submissions.

## Reusing the archived timing windows

The private deadline reader reproduced 4,094 deadline rejections, 4,083 missing previous callbacks at submission and 107 feasible at completion with zero added work. Joining the preceding real's eventual positive presentation timestamp to each rejected hook shows that **all 4,083 missing callbacks corresponded to a display still in the future**. The other 11 already had a preceding display by the hook. Faster delivery of callbacks alone cannot resolve the former cases.

Across all 4,094 rejections, completion minus the preceding display plus half the hook interval, expressed as `done − (previousDisplay + (hook − previousHook) / 2)`, was **5.44 / 7.53 / 8.54 ms** at P50 / P95 / P99. This retrospective calculation uses eventual timestamps regardless of callback order. It finds 108 early completions. The reader counts 107 because one previous callback was still unavailable at completion. Adding interpolation would consume more of that margin. FG1's 4.72 ms median interpolation activity is a separate measurement and cannot be added as a fixed cost.

For 4,083 rejections the worker began after the preceding hook and reported a ready spare by the estimated start of the real wait. Estimate that start as hook minus measured real acquisition duration. The real wait in this subset was 11.19 / 12.70 / 15.62 ms. The preceding real was still awaiting display at that estimate in 4,075 cases. The second-previous real had already displayed in 4,050. Presentation time does not establish when the pool recycled a surface. The estimate omits CPU encoding between acquisition and the hook. The live log cannot isolate the spare from capture, GPU work or queue depth.

The median time from estimated real acquisition start to display fell from 48.86–48.98 ms off to 36.90–37.29 ms on. This is consistent with a shallower queue and more waiting upstream. No input event was recorded.

## Standalone experiment

Apple M4, 144 Hz main screen, 1920 × 1080 BGRA Metal layer in a 960 × 540 point window, three drawables, one serial producer and one Metal queue. Four consecutive 120-real-frame runs used the same absolute sample cadence of three refresh ticks (20.83 ms). Each frame cleared the drawable to a sinusoidal color. The synthetic frame sampled the same function halfway between adjacent real samples. This tests scheduling with cheap GPU work and no interpolation, game or Wine.

The producer acquired real first, then any optional drawable. One command buffer completed before direct presentation. The paired run seeded with a real frame and then requested G followed by R using absolute presentation times at sample + 1.75 and + 3.25 ticks. The producer used no callback state for admission, scheduling or recycling. Handlers logged identity and display time and signaled a drain after the last submission. One iteration held at most two new drawables. The layer supplied backpressure. There was no application queue of pending pairs.

Two additional real-only runs deliberately scheduled R at sample + 4.25 ticks to leave a previous present outstanding. The second held an unused spare across the next real acquisition, then released and replaced it. This isolates an extra pool occupant under pressure. The paired run used a different target and released its midpoint through presentation.

All runs drained. The immediate control returned zero timestamps on its first three callbacks during startup. The other runs returned positive times throughout. The paired run returned 239 distinct drawable IDs in request order with strictly increasing timestamps, 120 real and 119 synthetic, with every midpoint bracketed. All requests preceded their targets, with a minimum lead of 0.36 ms. The previous real callback was absent at 105 of 119 paired submissions. In 104 cases the preceding real's presentation timestamp was later than the new hook. At acquisition start there were at most two earlier requests awaiting callbacks. These are callback observations, without an independent surface trace.

### Steady results

Frames 11–120 in each run, 110 real displays and 110 synthetic displays in the paired window. Rates use intervals divided by elapsed time. Times are milliseconds. P95 and P99 use nearest rank.

| Run | Real / combined FPS | Combined interval P50 / P95 / P99 | Real acquisition P50 / P95 / P99 | Sample to real P50 / P95 / P99 |
| --- | --- | --- | --- | --- |
| Immediate real | 47.90 / 47.90 | 20.88 / 27.83 / 34.79 | 0.08 / 0.18 / 0.19 | 11.92 / 21.45 / 23.56 |
| Scheduled real | 47.90 / 47.90 | 20.88 / 27.83 / 27.83 | 0.12 / 0.17 / 0.21 | 31.14 / 38.37 / 39.15 |
| Scheduled real with spare | 48.05 / 48.05 | 20.88 / 27.83 / 27.83 | 4.68 / 7.98 / 9.06 | 31.61 / 39.92 / 41.46 |
| Coordinated pair | 48.05 / 96.25 | 6.96 / 20.88 / 20.88 | 0.09 / 0.18 / 0.35 | 24.39 / 34.27 / 38.02 |

The spare added 7.81 ms to real acquisition P95 under the same schedule. This supports pool contention as a mechanism for FG3. The paired run moved some waiting to midpoint acquisition, which reached 2.31 ms P95 and 6.76 ms P99. Paired GPU command-buffer span was 0.45 / 0.68 / 0.83 ms. A real interpolation pass could consume the observed scheduling margin.

The paired run met the steady yield, real-rate and combined P95 targets against the immediate control. Its 219 intervals included 128 of one refresh tick, 74 of two and 17 of three. A three-tick real cadence has a fractional midpoint. The absolute midpoint error reached 6.96 ms P95. The improvement in the tail coexisted with bursts of closely spaced displays.

Sample time here is the CPU timestamp just before real acquisition. Sample-to-real P95 rose by 12.83 ms, below one immediate-control median interval of 20.88 ms. Measuring from the intended sample clock instead gives 23.46 versus 35.87 ms P95, a 12.41 ms increase. These are synthetic presentation delays. The immediate run had startup losses and the runs were short and sequential. Physical input, game response, sustained cadence and the cost of interpolation remain unmeasured.

## Follow-up design

The [standalone MetalFX follow-up](fg-metalfx-presentation.md) reports the fault injections, surface joins and short interpolation comparison.

Keep the single presentation owner and the three-drawable limit. Reuse the standalone probe and private reader. Compare the three-tick schedule with a four-tick real cadence and a matched immediate control. Inject a 5 ms readiness delay and a single 100 ms stall. Record target, actual request, acquisition, completion and presentation for each ID. Check whether a late pair can be skipped before acquiring a midpoint, with the real released promptly and the next pair re-anchored. A missing handler must leave the producer able to progress and teardown must report the missing event within a bounded timeout. The current probe waits for completion, has no late fallback and aborts on a drain timeout.

Require a direct surface join, ordered unique displays, no stale midpoint after the stall, bounded ownership, clean drain, at least 95% steady yield, real rate within 10% of control, improved combined P95 and no more than one baseline interval of added P95 delay. If the delay or spacing fails, stop and retain the evidence. Only after that test passes, substitute actual MetalFX in the standalone harness. Keep DXMT, Scale70 and combined modes gated pending measured input response and the other [P0 checks](../roadmap.md).
