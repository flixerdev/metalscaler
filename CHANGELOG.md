# Changelog

MetalScaler is experimental research software. Versions describe technical milestones, **not** supported game releases.

## [Unreleased]

- Tested the revised standalone FG host in Discovery Tour. Three 30-second off/on pairs showed zero generated displays. Mapped the shutdown overflow to Steam in the diagnostic launch and documented the remaining pacing, latency and shutdown gates in the [live report](docs/testing/odyssey-fg-pacing.md).

- Rechecked the standalone Odyssey display trace and documented the limits of the Wine exception evidence. The matched pacing and input-latency tests remain open. See the [research handoff](docs/handoff.md).

## [0.2.0-alpha.7] — 2026-12-26

- Measured Odyssey’s Low AA input at 1128 × 640 with the 70% modifier. Tested an experimental 1080p MetalFX route before the HUD pass.
- Recorded the first direct display evidence for the independent MetalFX frame interpolation prototype. The trace showed 29.79 real FPS and 58.83 combined displayed FPS.
- Documented timing, the cost of retaining native history, edge flicker and the remaining latency tests in [the research notes](docs/releases/v0.2.0-alpha.7.md).

## [0.2.0-alpha.6] — 2026-12-26

- Added the SwiftUI environment browser and diagnostics export for CrossOver and NotProton.
- Added a disposable deployment test with verified installation, restoration and interrupted-operation recovery.
- Passed 14 Swift tests, including a private WineMetal copy round trip. See [the app preview](docs/releases/v0.2.0-alpha.6.md).

## [0.1.0-alpha.1] — 2026-12-15

### Research milestones
- Demonstrated GPU-verified native FSR 4.1.2 INT8 Lite frames via FSR4Mac's live API in an arm64 Metal harness.
- Demonstrated a controlled D3D11-to-DXMT-to-native-FSR GPU pipeline with synchronization and D3D11 output consumption.
- Recorded controlled NGX/MetalFX temporal research and examined Odyssey's ReShade/NGX interception behavior.
- Added the MetalScaler Trace (`mstrace`) Python diagnostic CLI.
- Established initial C++20 library, research documentation, and validation planning.

See [full research pre-release notes](docs/releases/v0.1.0-alpha.1.md) for precise evidence, limitations, and next steps.

**Status:** Release notes prepared in the repository; publishing the corresponding GitHub Release/tag is a separate step.
