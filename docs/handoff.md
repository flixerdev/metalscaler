# MetalScaler research handoff · 26 December 2026

**Next session** — Start with [P0 in the roadmap](roadmap.md). Inspect the archived Wine exception and instrument the standalone FG path before changing geometry or combining features. The [MFG-Unlocker review](research/mfg-unlocker.md) explains the evidence behind the proposed gates.

## Verified baseline

The private Odyssey lab was restored to stock after testing. Preserve the separate manager checkout, the original FG build and the Scale70 evidence. The installed wrapper changed after the original baseline. Repoint the runtime links in a fresh copy to the archived matching version and verify the loaded modules before comparing runs. Use the private Odyssey FG handoff for deployment and rollback details.

- **70% Low AA, 1080p.** The observer identified 1128×640 inputs, 1344×756 native resolve and history, and a 1920×1080 SDR composite. The scene substitution toggled in the same process. In the short moving-scene pair, native reached 43.51 FPS over 252 intervals and Temporal reached 39.58 over 92. Median GPU activity rose from 16.03 to 19.59 ms. The 2.80 ms median for three matched stages covered 78 intervals. This sample showed a cost and visible edge and rooftop flicker. Camera drift and animation limit attribution.
- **Standalone FG at 100%.** A synthetic translation and a live camera turn showed a midpoint. The live display join matched 142 real and 139 generated swaps in 4.76 seconds. Real and combined rates were 29.79 and 58.83 FPS. Combined P95/P99 intervals were 29.62/97.42 ms. Median real hook-to-display time was 43.61 ms. The later Wine stack overflow remains unexplained. No matched input-latency result exists.
- **Evidence boundaries.** The direct-present reader joins requests, surfaces, handlers and callbacks because command-buffer IDs are zero. Keep the display window distinct from longer callback counts. The earlier clean 70% result used another scene and launch. The [release notes](releases/v0.2.0-alpha.7.md) give the public measurements.

## Open integration decisions

The FG host currently accepts 1608×904 motion and depth and a 1080p scene. At 70%, the native scene is smaller and the motion and depth are 1128×640. The build modes use separate paths. Validate the new descriptor and full-size scene independently before adding a combined mode.

The recorded SDR substitution can precede a rejected submission. Require a current-frame stock fallback before enabling replacement. Check b6 jitter, vector sign, depth, history resets and missing lists against the flickering edges. The cause of the flicker remains open.

The next useful evidence is a matched FG off/on comparison with acquisition, completion and display timestamps, input markers, missed drawables and clean teardown. Keep the existing synthetic and live midpoint results as reference fixtures. The combined path is a proposal.
