<div align="center">
  <img src="assets/metalscaler-mark.svg" alt="MetalScaler logo" width="116" />
  <h1>MetalScaler</h1>
  <p><strong>Exploring native Metal graphics enhancement for Windows games on Apple silicon.</strong></p>
  <p>
    <img alt="Status: research prototype" src="https://img.shields.io/badge/status-research%20prototype-536DFE?style=flat-square" />
    <img alt="Platform: macOS and Apple silicon" src="https://img.shields.io/badge/platform-macOS%20%7C%20Apple%20silicon-242938?style=flat-square" />
    <img alt="Graphics: Metal and MetalFX" src="https://img.shields.io/badge/graphics-Metal%20%2B%20MetalFX-16A995?style=flat-square" />
  </p>
</div>

MetalScaler is an early-stage project exploring whether a native macOS middleware layer can add image upscaling to Windows games running through CrossOver or Wine. The first goal is modest and measurable: prove a MetalFX spatial-scaling path, then investigate whether it can be integrated safely into a graphics translation backend.

> **Current status:** this repository is a project scaffold. It does not inject into games, upscale live frames, or generate frames yet. The integration strategy still needs to be validated.

## Why explore this?

Rendering below a display's native resolution can reduce the number of pixels a game must shade. A separate scaling pass could then enlarge the image for display. This is a useful direction to investigate on Apple silicon, where many Windows games rely on compatibility layers and do not expose a common upscaling interface.

![Illustrative pixel workload by render scale](assets/render-scale.svg)

The chart shows pixel-count math only: scaling both image dimensions to 70% produces 49% as many pixels. It does **not** predict a 2× frame rate or any particular FPS gain. Real results depend on CPU limits, GPU workload, memory traffic, scaler cost, and the game.

## The idea

![Proposed graphics integration path](assets/graphics-path.svg)

The most important unknown is access to the game's render target at the right point in the backend's frame lifecycle. A translated Metal texture is not automatically safe to replace or process: synchronization, ownership, formats, and presentation all need careful investigation.

## A staged plan

![MetalScaler proposed roadmap](assets/roadmap.svg)

The first substantial milestone is a standalone MetalFX spatial-scaling proof of concept. Game integration comes after the processing path works and the backend interception strategy is understood. Frame generation is a later research direction, not a feature claim.

## Related work and ecosystem

MetalScaler sits in an active graphics research area. These projects solve different parts of the problem and are useful references for architecture, APIs, and validation:

| Project | What it contributes | What MetalScaler can learn |
|---|---|---|
| [FSR4 Native macOS](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos) | A community implementation of FSR 4 for Metal, including a CrossOver path that redirects supported DLSS calls through D3DMetal. | A concrete example of native Metal kernels and a game-facing integration path. Its published hardware notes report physical timings on M5; M1–M4 timings are not reported there, so they should not be extrapolated to our M4 target. |
| [OptiScaler](https://github.com/optiscaler/OptiScaler) | Windows middleware that replaces supported in-game upscaler interfaces and has experimental frame-generation paths. | A useful reference for profiles, backend selection, compatibility notes, and the limits of relying on game-provided temporal interfaces. |
| [DXMT](https://github.com/3Shain/dxmt) | A Metal-based Direct3D 11/10 implementation for macOS and Wine. | A candidate backend to study for frame/resource lifecycle and possible integration points; this project does not assume DXMT exposes a stable plug-in API. |
| [Apple MetalFX](https://developer.apple.com/documentation/metalfx) | Platform APIs for spatial and temporal scaling, plus frame interpolation capabilities on supported devices and OS versions. | The likely first native processing API to evaluate, subject to runtime capability checks and required input-resource availability. |
| [Apple Game Porting Toolkit](https://github.com/apple/game-porting-toolkit) | Apple’s resources and tooling for bringing games to Apple platforms. | Context for the translation environment and graphics debugging workflow. |

These projects are independent. MetalScaler is not affiliated with Apple, AMD, CodeWeavers, DXMT, OptiScaler, or the FSR4 Native macOS maintainers. Their names and technologies remain the property of their respective owners.

### What this means for our scope

The FSR4 Native macOS project shows that Metal-native upscaling and a CrossOver/D3DMetal route are active areas of work. It also sharpens MetalScaler’s research question: can a backend expose a safe, well-defined image-processing point for games that do **not** already call a supported temporal upscaler? That broader path is still unproven here. First, compare supported integration routes, document their constraints, and build a standalone MetalFX spatial-scaling prototype.

FSR4, MetalFX, and other upscalers are distinct technologies. This project will not bundle, repackage, or claim compatibility with third-party model data or binaries without reviewing the applicable source, license, and technical requirements.

![Input requirements for spatial scaling, temporal scaling, and frame interpolation](assets/input-requirements.svg)

This is why the project is staged: start with image-only spatial processing, then investigate whether a backend can expose the richer resources and scheduling needed for temporal features. The exact MetalFX inputs and supported configurations must be checked against Apple's API documentation and the runtime device.

## Feature boundaries

| Capability | Typical information needed | MetalScaler status | Main engineering question |
|---|---|---|---|
| Spatial upscaling | Color image and output dimensions | First prototype target; not implemented | Can the backend provide a safe texture and accept the processed output? |
| Temporal upscaling | Color plus temporal inputs such as depth, motion, and history, depending on API | Research only | Can those inputs be identified and synchronized reliably? |
| Frame interpolation | Consecutive frames and API-specific motion data, plus correct presentation scheduling | Future research | Can generated frames be paced without unacceptable latency or visual artifacts? |

## What may be possible

- **Spatial upscaling:** the first target; uses a color image and is the most practical capability to prototype.
- **Temporal reconstruction:** a future investigation that depends on getting depth, motion vectors, and temporal history.
- **Frame interpolation:** an ambitious research area. Final-frame optical flow may produce artifacts and add latency; quality and pacing need measurement.

No feature is considered broadly compatible until tested and documented. A generated frame can improve perceived motion smoothness, but it does not increase the game's simulation or input-sampling rate.

## Engineering priorities

1. **Capability discovery:** query the active Metal device and scaler/interpolator support at runtime rather than assuming every Apple GPU exposes the same features.
2. **Resource lifecycle:** identify texture format, dimensions, color space, ownership, command queue, and synchronization at any candidate backend hook.
3. **Fallback behavior:** preserve the original frame if processing is unsupported or fails; never make a graphics experiment a prerequisite for launching the game.
4. **Measurement:** report scaler GPU time separately from whole-game frame rate, and record frame-time pacing, latency, output quality, and test conditions.
5. **Compatibility records:** maintain a per-title matrix with game version, CrossOver/Wine version, backend, API, macOS version, hardware, feature path, and known issues.
6. **Safe experimentation:** use isolated development builds and test bottles, with a clear restore path for any backend changes.

## What success looks like

The first end-to-end milestone is deliberately narrow: one documented test configuration, a stable point to access the game's color image, MetalFX spatial scaling to the chosen output size, and measurements showing the processing cost and visual result. It will not be described as universal support.

## Starter layout

```text
include/metalscaler/   Public C++ headers
src/                   Core library source
assets/                Logo and project diagrams
docs/                  Architecture notes and roadmap
```

The C++20 core is intentionally small and UI-independent. Metal, MetalFX, backend integration, and a SwiftUI control app are planned research areas; they are not implemented in this scaffold.

## Build

Requires CMake 3.24+ and a C++20 compiler.

```sh
cmake -S . -B build
cmake --build build
```

## Development principles

- Prove each graphics stage in isolation before integrating it into a game backend.
- Use separate development builds and test bottles; do not experiment against a user's everyday CrossOver setup.
- Measure image quality, GPU processing time, frame pacing, and latency.
- Document the exact hardware, OS, compatibility backend, and test conditions for any reported result.
- Keep estimates separate from benchmarks and mark experimental behavior clearly.

## Project information

- **Repository:** `MetalScaler`
- **Suggested GitHub description:** *An experimental macOS graphics middleware exploring MetalFX upscaling for Windows games running through CrossOver and Wine.*
- **License file in the GitHub repository:** GNU Lesser General Public License v2.1 (`LICENSE`). Confirm this matches the intended project license before distributing releases or accepting outside contributions.

See [the roadmap](docs/roadmap.md), [architecture notes](docs/architecture.md), [research notes](docs/research.md), and [contribution guide](CONTRIBUTING.md).

