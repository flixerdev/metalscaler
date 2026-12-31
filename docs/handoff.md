# MetalScaler research handoff · January 1, 2027

Start with the [Attika comparison and test instructions](research/2027-01-01-consumer.md). Keep the native fallback and GPU selection checks. Measure the diagnostic overhead separately before changing the reconstruction path. The earlier checkpoints below describe the evidence available on December 28.

## December 28 checkpoint

**Original plan** — Start from the [live MetalFX shadow](research/2026-12-28-live-metalfx.md). All 12 shadow outputs matched replay with corrected jitter precision. The guarded trial issued zero writes because the SDR resource failed the back-buffer check. Log DXGI retrieval, descriptor and identity outcomes separately and find the final writer. Test partial HUD coverage, cuts and rejected evaluations before profiling. Use the [delayed launch controls](research/2026-12-27-stock-dxmt-temporal.md#delayed-launch-and-observer-controls--27-december-2026) and keep the Ubisoft overlay disabled.

Keep FG3 and FSR4 paused. The [FG1 single-owner test](testing/fg1-single-owner.md) matched 471 swaps. Delaying acquisition yielded 116/118 midpoints against 115/118 for early acquisition. Spacing remained outside the target. Keep the 1 ms reference and test request lead under pressure before changing the game host.

## FG3 live evidence

FG3 reached Discovery Tour at 100% density. Three alternating 30-second pairs yielded zero generated displays from 4,154 eligible submissions. Real FPS fell 4.2–5.1% and combined P95 worsened in each pair. The first direct trace was interrupted during finalization. The six windows use presentation callbacks. Two pairs had zero timestamps. The input latency proxy remains unavailable.

The diagnostic run mapped the early fault to an Odyssey launch process and the later stack overflow to Steam after guest exit. The latter followed a Steam client write fault and repeated Wine exception handling faults. The timing launch repeated the early fault. Both drained and rolled back to the verified stock hashes. The Steam launch command returned 1 on the timing run. The origin of the shutdown fault remains open.

Keep P0.1 and P0.2 open. Verify the effect of a missing handler and clean exit before a live FG run. P0.3 can proceed independently in a synthetic host. The next comparison needs synchronized input markers and independently observed real responses. Keep the original prototype as the direct display reference.

## Verified baseline

The private Odyssey lab was restored to stock after testing. Preserve the separate manager checkout, the original FG build and the Scale70 evidence. The installed wrapper changed after the original baseline. Repoint the runtime links in a fresh copy to the archived matching version and verify the loaded modules before comparing runs. Use the private Odyssey FG handoff for deployment and rollback details.

- **70% Low AA, 1080p.** The observer identified 1128×640 inputs, 1344×756 native resolve and history, and a 1920×1080 SDR composite. The scene substitution toggled in the same process. In the short moving-scene pair, native reached 43.51 FPS over 252 intervals and Temporal reached 39.58 over 92. Median GPU activity rose from 16.03 to 19.59 ms. The 2.80 ms median for three matched stages covered 78 intervals. This sample showed a cost and visible edge and rooftop flicker. Camera drift and animation limit attribution.
- **Standalone FG at 100%.** A synthetic translation and a live camera turn showed a midpoint. The live display join matched 142 real and 139 generated swaps in 4.76 seconds. Real and combined rates were 29.79 and 58.83 FPS. Combined P95/P99 intervals were 29.62/97.42 ms. Median real hook-to-display time was 43.61 ms. The later Wine stack overflow remains unexplained. No matched input-latency result exists.
- **Evidence boundaries.** The direct-present reader joins requests, surfaces, handlers and callbacks because command-buffer IDs are zero. Keep the display window distinct from longer callback counts. The earlier clean 70% result used another scene and launch. The [release notes](releases/v0.2.0-alpha.7.md) give the public measurements.

## Open integration decisions

The FG host currently accepts 1608×904 motion and depth and a 1080p scene. At 70%, the native scene is smaller and the motion and depth are 1128×640. The build modes use separate paths. Validate the new descriptor and full-size scene independently before adding a combined mode.

The recorded SDR substitution can precede a rejected submission. Require a current-frame stock fallback before enabling replacement. Check b6 jitter, vector sign, depth, history resets and missing lists against the flickering edges. The cause of the flicker remains open.

The next comparison needs a direct display join, stage-specific GPU cost and synchronized input markers. Keep the existing synthetic and live midpoint results as reference fixtures. The combined path is a proposal.
