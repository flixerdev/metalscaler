# Changelog

MetalScaler is experimental research software. Versions describe technical milestones, **not** supported game releases.

## [Unreleased]

- Continue testing temporal reconstruction and frame pacing in real gameplay.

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
