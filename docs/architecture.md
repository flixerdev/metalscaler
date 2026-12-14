# Architecture notes

## Design constraints

- Start with a standalone MetalFX spatial scaler and a synthetic/test image.
- Treat every backend-specific hook as an experiment until its lifecycle and synchronization are documented.
- Query device/API capabilities at runtime and preserve an unprocessed-frame fallback.
- Keep technology adapters separate: MetalFX, any future FSR implementation, and frame interpolation have different inputs, licensing, and behavior.

## Intended data path

A Windows game renders through a compatibility backend such as DXMT or D3DMetal. A backend integration may expose a Metal-compatible color texture before presentation. MetalScaler would process that texture and return an output texture for presentation.

This path is a hypothesis to investigate, not an implemented feature. Resource ownership, command queue synchronization, color format, resize behavior, and presentation timing all need to be proven in an isolated development build.

## Processing stages

1. **Capture and inspect:** identify a safe interception point and characterize the texture and frame lifecycle.
2. **Spatial scaling:** send the source color image through MetalFX spatial scaling to a chosen output size.
3. **Present:** integrate the output into the backend presentation path without breaking synchronization.
4. **Measure:** record GPU time, frame pacing, image quality, and overhead against a repeatable baseline.

## Integration research references

The [FSR4 Native macOS project](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos) documents one CrossOver/D3DMetal route centered on redirecting supported DLSS calls. [OptiScaler](https://github.com/optiscaler/OptiScaler) demonstrates replacement through existing game upscaler interfaces. Both are useful references, but neither proves a generic MetalScaler final-image interception path. See [research notes](research.md) for scope and hardware caveats.

## Future work

Temporal scaling and frame interpolation require more than a final color image. Depth, motion vectors, history, HUD handling, and correct scheduling may be needed. Generic optical flow can be explored as an experiment, with artifacts and latency clearly documented.
