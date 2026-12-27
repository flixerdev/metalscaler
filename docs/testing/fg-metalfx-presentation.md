# Standalone MetalFX presentation · 26 December 2026

**Decision.** Coordinated presentation survived the interpolation cost in a short four-tick run. The real rate stayed within 10% of control, 47 of 49 warmed midpoints displayed, and combined P95 fell from 34.79 to 27.83 ms. The synthetic control reached 20.88 ms. MetalFX increased P95 midpoint error from 3.48 to 10.44 ms, more than one observed refresh interval. Stop here. The timing margin is too narrow to justify integration.

## Presentation and fault checks

Apple M4, macOS 27.2, 144 Hz main display. The [earlier presenter](fg-coordinated-presentation.md) used a 1920 × 1080 layer in a titled window. The follow-up used a borderless 1920 × 1080 point window with a 3840 × 2160 BGRA layer for the main comparisons. The display link reported 6.945 / 7.000 / 7.014 ms at P50 / P95 / P99 between timestamps in the three-tick control. Four-tick control measured 6.945 / 7.000 / 7.000 ms. Display swaps clustered around multiples of 6.958 ms. These observations describe this session. They leave variable refresh behavior outside the sample open.

A serial producer acquired the real drawable first. It used the intended sample clock, with the real target at sample plus cadence plus 0.25 ticks and the midpoint half a cadence earlier. It required 1 ms of remaining time before optional acquisition and checked the deadline again after GPU completion. Rejection released the real immediately and restarted the sample clock at completion. The first real seeded each run. Immediate controls shared the cadence and rendering setup. The producer held at most two new drawables in one iteration, with three in the layer pool. No application queue held pairs. The producer used callback counts only at teardown.

**Surface evidence.** Metal System Trace recorded composited swaps in both configurations. For each request we matched the client surface ID to the surface listed for the presenter in the displayed frame, then checked drawable identity, handler status, order and clock agreement. The compositor reused output surfaces and sometimes reported two client surfaces with one frame number. We used the frame and client surface together. The main run matched all 1,431 measured requests to unique ordered swaps after 24 warm-up presents. The spread in callback minus swap clock offsets was under 1 µs. This establishes client surface correlation through composition. Direct scanout remains unverified.

Each run used 120 real samples. The table covers samples 11–120, including the deliberate stall in stress rows. Rates use intervals divided by elapsed time for each stream. Times are milliseconds, with median and nearest-rank tails. Delay starts immediately before real acquisition. Spacing error is the absolute distance from the midpoint of adjacent displayed real frames, using only complete brackets.

| Ticks and run | Midpoints | Real / generated / total FPS | Combined interval P50 / P95 / P99 | Real delay P50 / P95 / P99 | Spacing error P50 / P95 / P99 |
| --- | --- | --- | --- | --- | --- |
| 3 immediate | — | 47.90 / 0 / 47.90 | 20.88 / 27.83 / 34.79 | 11.95 / 23.57 / 37.68 | — |
| 3 synthetic | 109/110 | 46.76 / 46.33 / 93.24 | 6.96 / 13.92 / 20.88 | 22.73 / 27.56 / 51.32 | 3.48 / 3.48 / 13.92 |
| 3 stress | 109/110 | 45.80 / 45.38 / 91.34 | 6.96 / 13.92 / 20.88 | 24.65 / 30.53 / 32.80 | 3.48 / 3.48 / 6.96 |
| 4 immediate | — | 36.01 / 0 / 36.01 | 27.83 / 34.79 / 34.79 | 12.95 / 15.91 / 22.41 | — |
| 4 synthetic | 110/110 | 36.01 / 36.01 / 72.02 | 13.92 / 13.92 / 20.88 | 29.71 / 35.04 / 38.27 | 0 / 3.48 / 3.48 |
| 4 stress | 109/110 | 34.73 / 34.41 / 69.31 | 13.92 / 20.88 / 34.79 | 30.79 / 41.23 / 42.23 | 0 / 6.96 / 10.44 |

The steady runs cleared the 95% yield, 10% real-rate, combined P95 and one baseline interval delay gates. Added P95 delay was 3.99 and 19.13 ms against control medians of 20.88 and 27.83 ms. Three ticks produced 110 one-tick and 105 two-tick intervals among 217 intervals. Four ticks produced 210 two-tick intervals among 219. The integer midpoint motivated the four-tick interpolation trial.

Stress delayed readiness by 5 ms after real acquisition, replacing that delay at sample 60 with a requested 100 ms stall. Observed stalls were 103.15 and 102.99 ms. Both skipped optional acquisition and issued the real request within 0.02 ms of GPU completion. Real display followed completion by 12.52 and 12.98 ms. The next sample was scheduled one cadence after completion. The first subsequent midpoint was bracketed by real frames 60 and 61, with 10.44 ms spacing error in both runs. No old midpoint crossed the stall. The three-tick steady run also rejected one late pair after acquiring the optional drawable. Its maximum optional wait was 34.68 ms. A preflight check cannot bound a blocking acquisition.

In a separate four-tick run we omitted the app handler for midpoint 40. The trace matched its surface and the producer reached midpoint 120. One other pair missed its deadline. Teardown reported 237 callbacks for 238 requests after 500.48 ms and exited. Normal runs drained in at most 40.56 ms. This tests an absent app notification. It leaves GPU hangs and blocked acquisition outside the drain timeout.

**Earlier attempts.** The initial trace stopped at 119 callbacks for 120 immediate requests, with three zero times. We retained it and added warm-up. The warmed titled-window run matched 1,418 requests, including the deliberate missing notification. Its steady yields were 108/110 and 110/110. With a sleep-based 5 ms injection, median delay was 6.26 ms and stress yields were 98/110 and 108/110. The main run changed both the window and the final wait to a short spin. The results cannot isolate these changes.

## Actual interpolation

One short sequence of 60 real samples per mode used the four-tick schedule. All three modes used the same translated input and full-screen draw. The native harness supplied 1920 × 1080 RGBA8 color and output, 1608 × 904 reversed depth at 0.05 and RG16Float motion of −16 × 1608/1920 input pixels horizontally. The image moved right 16 pixels per sample. The synthetic control copied the exact half-step. MetalFX reset history on the first input. The final output readback matched the expected +424 pixel translation between +416 and +432. On an interior RGB grid sampled every three columns and four rows, mean absolute error was zero at +424, 4.96 at either adjacent pixel and 17.18 / 17.25 at the endpoints on a 0–255 scale. This checks one translation and one output.

One queue serialized input copies, interpolation and drawable rendering. Each command buffer completed before the next stage or reuse of the textures. The real drawable stayed held through interpolation. The optional drawable was acquired after interpolation when time remained. All buffers completed successfully. The synthetic control used an extra copy in its input stage. The comparison includes that difference and the cost of synchronous waits.

The first immediate callback had zero time. The last real frame had a positive callback timestamp but lacked a matching request and swap in the exported trace. We matched 293 of 295 measured requests between these boundaries, with clock offset spread below 1 µs. All three modes below use samples 11–59 for comparable, surface-matched windows. Including sample 60 from callbacks alone gives MetalFX 48/50 midpoints and 35.21 real / 69.01 combined FPS.

| Run | Midpoints | Real / generated / total FPS | Combined interval P50 / P95 / P99 | Real interval P50 / P95 / P99 | Real delay P50 / P95 / P99 |
| --- | --- | --- | --- | --- | --- |
| Immediate | — | 36.31 / 0 / 36.31 | 27.83 / 34.79 / 62.63 | 27.83 / 34.79 / 62.63 | 15.96 / 24.80 / 44.90 |
| Synthetic | 49/49 | 36.12 / 36.12 / 72.23 | 13.92 / 20.88 / 20.88 | 27.83 / 34.79 / 34.79 | 30.52 / 37.50 / 38.22 |
| MetalFX | 47/49 | 35.02 / 33.73 / 68.61 | 13.92 / 27.83 / 41.75 | 27.83 / 34.79 / 48.71 | 31.77 / 37.46 / 41.25 |

| Run | Real acquisition P50 / P95 / P99 | Optional acquisition P50 / P95 / P99 | Spacing error P50 / P95 / P99 |
| --- | --- | --- | --- |
| Immediate | 0.042 / 0.136 / 0.988 | — | — |
| Synthetic | 0.090 / 0.161 / 0.181 | 0.041 / 0.063 / 0.091 | 0 / 3.48 / 6.96 |
| MetalFX | 0.056 / 0.102 / 0.118 | 0.044 / 0.064 / 0.074 | 6.96 / 10.44 / 17.40 |

MetalFX added 12.66 ms to real delay P95 against immediate control. From the intended sample clock the increase was 10.89 ms. The median time remaining after drawing fell from 7.88 ms with synthetic midpoints to 2.99 ms with MetalFX. Across 60 interpolation buffers, 197 labeled GPU intervals matched the buffer windows. The union of active intervals per buffer for samples 11–60 measured 6.21 / 7.61 / 8.29 ms. The corresponding command-buffer spans were 6.23 / 7.61 / 8.43 ms.

The full trial yielded 56/59 eligible pairs, just below 95%. Sample 2 missed before optional acquisition. Samples 55 and 56 finished interpolation with 1.74 and 1.87 ms remaining. Drawing finished 0.84 and 0.04 ms late. Both fell back to immediate real presentation. The optional waits were below 0.08 ms on those samples. This localizes the misses to the remaining presentation budget after interpolation. A single short sequence leaves run-to-run variance open. The one-refresh spacing comparison is a diagnostic here. The original gates specified a combined P95 improvement without a numeric midpoint error limit.

## Original follow-up plan

Repeat only the four-tick standalone comparison with the same translated input. Log request lead against the observed display-link phase and the next actual swap. Test a single earlier admission cutoff that reserves measured drawing and presentation time before acquiring the optional drawable. Compare yield, spacing and delay against the existing schedule, including startup. Require a complete surface join and report any missed frames. Keep the [integration gates](../roadmap.md) open. These synthetic delays contain no input event or game response.

## Four-tick reserve comparison · 26 December 2026

**Keep the 1 ms reference.** A 2.8 ms reserve moved rejection ahead of optional acquisition more often, but full-run delivery fell from 111/118 (94.1%) to 108/118 (91.5%). Neither reached 95%. The best individual run reached 35.21 real and 69.01 combined FPS after warm-up. It still missed four of 59 eligible pairs across the full run.

### Method

The previous trace contained 48 warmed generated requests with complete surface joins. Time from the admission check through optional acquisition, drawing and the Core Animation request measured 1.92 / 2.80 / 3.66 ms at P50 / P95 / P99. We used the rounded P95 as the new threshold. The producer required that much time before the midpoint target to start optional acquisition. The completion check and immediate fallback stayed in place.

One trace used the same four-tick MetalFX workload, translation, window, three-drawable pool and serial queue. After 24 warm-up presents we ran four 60-sample sequences in 1, 2.8, 2.8, 1 ms order, resetting history at each first sample. The threshold was the only scheduling change. We held the window open for 600 ms after the final drain to capture the trace boundary. Each sequence used its own sample clock. The final output matched the earlier midpoint readback byte for byte.

All 459 measured requests matched unique, ordered client surface swaps through composition, with positive timestamps and a callback-to-swap clock offset spread below 0.6 µs. All four drains completed within 13 ms. The display link reported 6.945 / 7.000 / 7.042 ms between timestamps at P50 / P95 / P99, with a 31.17 ms maximum gap. The observed swap intervals clustered around multiples of 6.958 ms. Display-link gaps alone cannot establish changes in physical refresh.

### Results

Full runs include startup. Warmed rows cover samples 11–60. Rates use elapsed display time within each sequence. Spacing error uses complete real brackets. Delay starts before real acquisition. Times are milliseconds.

| Run | Reserve | Full midpoints | Early / late skips | Full real / combined FPS | Full combined P95 | Full spacing P95 | Full real delay P95 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 1 | 55/59 | 1 / 3 | 34.05 / 65.80 | 27.83 | 13.92 | 40.72 |
| 2 | 2.8 | 53/59 | 5 / 1 | 33.12 / 62.87 | 41.75 | 17.40 | 39.96 |
| 3 | 2.8 | 55/59 | 4 / 0 | 34.47 / 66.60 | 20.88 | 6.959 | 37.56 |
| 4 | 1 | 56/59 | 2 / 1 | 34.19 / 66.64 | 27.83 | 13.92 | 43.14 |

| Run | Warmed midpoints | Real / combined FPS | Combined interval P50 / P95 / P99 | Spacing error P50 / P95 / P99 | Real delay P50 / P95 / P99 | Interpolation GPU P50 / P95 / P99 |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 47/50 | 34.52 / 66.97 | 13.92 / 27.83 / 62.63 | 3.48 / 13.92 / 27.83 | 31.30 / 40.72 / 58.67 | 5.63 / 7.41 / 7.71 |
| 2 | 47/50 | 33.85 / 65.70 | 13.92 / 27.83 / 62.63 | 3.48 / 17.40 / 24.35 | 30.76 / 40.53 / 79.00 | 4.99 / 6.64 / 7.35 |
| 3 | 48/50 | 35.21 / 69.01 | 13.92 / 20.88 / 34.79 | 3.48 / 6.959 / 10.44 | 30.53 / 37.72 / 39.32 | 4.85 / 6.53 / 7.49 |
| 4 | 47/50 | 34.02 / 66.01 | 13.92 / 20.88 / 69.58 | 0 / 13.92 / 31.31 | 32.22 / 56.35 / 65.30 | 4.55 / 6.60 / 8.20 |

The larger reserve produced 95/100 warmed midpoints against 94/100. Its best P95 spacing was about one refresh interval. Both larger-reserve runs had lower full-run real delay P95 than the two reference runs, but the second run reached 79 ms at P99. Warmed GPU activity varied with run order. The earlier 6.21 ms median and 37.46 ms real delay P95 came from a separate 49-sample window. These four runs leave a causal latency improvement uncertain.

### Request lead and refresh phase

Lead is the midpoint target minus the traced Core Animation request time. Phase is the time from that request to the next observed display-link timestamp. We grouped successful generated requests across all four runs at 3 ms, close to the tested reserve. Each cell gives the count and median absolute midpoint error.

| Request lead | Next link timestamp under 3 ms away | Next link timestamp at least 3 ms away |
| --- | --- | --- |
| Under 3 ms | 12 · 3.48 ms | 56 · 6.96 ms |
| At least 3 ms | 114 · 0 ms | 37 · 3.48 ms |

With at least 3 ms of lead, median swap lateness relative to target was 4.81 ms versus 10.59 ms with less lead. The phase groups overlap strongly with lead. This association supports measuring both before changing the schedule. It does not establish a compositor deadline. One request crossed its target by 0.018 ms between the app request and the traced request.

The reserve would have excluded two late attempts in run 1 with only 1.70 and 1.14 ms available. It could not cover the 17.79 ms optional wait in run 1 with 6.73 ms available, or the 37.93 ms wait in run 2 with 4.36 ms available. At the latter acquisition the preceding real swap was still 43.80 ms away. In run 4 two real acquisitions waited 17.40 and 15.82 ms with both previous requests still awaiting display. The trace establishes pending displays, with surface recycling time unknown.

**Planned experiment.** Retain the 1 ms reference and repeat the same four-run order. Change only the initial sample phase in the two middle runs. Anchor the first sample to an observed display-link target, then keep the existing four-tick clock and fallback. Compare actual request lead, phase, acquisition waits, full yield and real delay against the outer runs. Require at least 95% full yield, combined P95 near 20.88 ms, spacing below one observed tick and no increase in real delay before extending the trial. Keep integration gated.

The [December 27 follow-up](fg3-phase-2026-12-27.md) reports the initial phase and worker tests.
