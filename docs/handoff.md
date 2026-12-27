# MetalScaler research handoff · 27 December 2026

**Next session** — Start with the [Odyssey gameplay and captured HUD results](research/2026-12-27-stock-dxmt-temporal.md#1128640-gameplay-and-captured-hud--27-december-2026) and [validation plan](superpowers/plans/2026-12-27-stock-dxmt.md). Both input sizes support unit motion and recorded jitter on signed pans. The 1128×640 capture verified native history continuity and SDR submission identities. RT1/2 snapshots precede the draw. Stock replay with the captured HUD passed seven protected fault tests. Keep native routing and one owner per context. Verify the actual SDR target, post-draw RT1/2 and execution-derived rejection in a live shadow before performance tests. The live shadow retry stalled at the warning screen before capture. The same GPU routine passed six protected faults in a game-free host. Compare startup with the successful observer before retrying. The isolated clone passed rollback checks.

Pause FG3 scheduler work. Use native reconstruction for the independent FG control. Test the [Apple presentation model](https://github.com/apple/game-porting-toolkit/tree/main/game-porting-skills/skills/using-metalfx-frame-interpolation) with one owner of both drawables against the [December 27 reference](testing/fg3-phase-2026-12-27.md). Keep the 1 ms reserve as a comparison point. Require complete surface joins and the [P0 gates](roadmap.md) before live deployment.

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
