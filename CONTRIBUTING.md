# Contributing

MetalScaler is an experimental temporal reconstruction project. Start with the [community guide](docs/community.md) and run `tools/verify.sh` before submitting a change. Contributions should help answer a concrete feasibility question or make the state of the project more reproducible.

## Useful contributions

- Reproducible observations of existing DXMT, D3DMetal, DXVK, or MetalFX behavior.
- Small, isolated experiments with a clear input, output, and measurement method.
- Source-backed corrections to the prior-art review.
- Improvements to the build scaffold that do not imply unimplemented features are available.

## Evidence to include

For graphics results, include the hardware, macOS version, game and version, wrapper/backend and exact revision, graphics API, source/output dimensions, scene or capture, measurement method, and whether timings are GPU-pass or whole-game timings. Separate measured results from estimates.

## Safety and scope

Use a separate development build and test bottle. Do not patch a daily CrossOver installation or redistribute proprietary game assets. Before proposing copied code, shaders, models, or binaries, identify their origin and license. Discuss scope-changing work before adding a new backend or user-facing feature.
