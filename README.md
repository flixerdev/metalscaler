<div align="center">
  <img src="assets/metalscaler-mark.svg" alt="MetalScaler mark" width="84" />
</div>

# MetalScaler

A macOS graphics middleware **research project** focused on the rendering paths used by Windows games under Wine and CrossOver.

> **Project state:** this repository contains a small C++ build scaffold and technical research. It does not currently intercept a game, process a live frame, provide a control app, or implement an upscaler. No game compatibility or performance result is claimed.

## Why this repository exists

Apple’s MetalFX provides spatial and temporal scaling APIs, while compatibility layers translate game graphics APIs such as Direct3D into Metal or Vulkan. Connecting those pieces is the hard part: a translated resource is owned and scheduled by a backend, and a frame effect must fit into that backend’s synchronization and presentation path.

A project in this area should not start by promising universal injection. Existing tools already cover meaningful cases: **DXMT documents MetalFX spatial scaling on its D3D10/11 swapchain**, and a separate project demonstrates replacement of a specific D3DMetal temporal-scaler path. MetalScaler must first establish whether a useful, safe gap remains; it should not duplicate existing behavior by assumption.

![Existing graphics paths and the unresolved integration boundary](assets/graphics-path.svg)

## What the upstream work tells us

| Project or API | Verified capability / approach | Relevance to MetalScaler |
|---|---|---|
| [DXMT](https://github.com/3Shain/dxmt) | Its configuration documents `DXMT_METALFX_SPATIAL_SWAPCHAIN=1` and `d3d11.metalSpatialUpscaleFactor`. DXMT is a D3D10/11-to-Metal layer. | The first baseline to study for D3D11. The factor scales the swapchain dimensions; it does not, by itself, choose a lower internal game resolution. Determine whether the game's own resolution controls plus this output scaling meet the target use case. |
| [FSR4 Native macOS](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos) | The project describes a native Metal FSR4 implementation and a CrossOver/D3DMetal route that replaces a supported DLSS temporal-scaler path. | A concrete, backend-specific integration reference. It is not evidence of a universal final-image hook. Its current hardware notes report physical timings on M5 and explicitly leave M1–M4 timings unmeasured. |
| [OptiScaler](https://github.com/optiscaler/OptiScaler) | Intercepts supported in-game upscaler interfaces and routes their inputs to another implementation. Support varies by API, game, and input interface. | A reference for interface substitution, per-game compatibility records, configuration, and the limits of relying on engine-provided resources. |
| [MetalFX](https://developer.apple.com/documentation/metalfx) | Apple provides spatial and temporal scaling APIs and frame interpolation. Temporal and interpolation workflows use additional frame data and presentation coordination. | The native processing API to evaluate after establishing input texture formats, device support, color handling, and where the effect can safely run. |
| [DXVK](https://github.com/doitsujin/dxvk) + [MoltenVK](https://github.com/KhronosGroup/MoltenVK) | DXVK translates Direct3D calls to Vulkan; MoltenVK implements Vulkan over Metal on Apple platforms. | A separate resource path from a backend that exposes Metal directly. A shared Metal device underneath does not make Vulkan and Metal resources interchangeable. |

These are independent projects. MetalScaler is not affiliated with Apple, AMD, CodeWeavers, DXMT, OptiScaler, or the FSR4 Native macOS maintainers. Names and trademarks belong to their owners.

## Assassin's Creed Odyssey investigation

The initial static inventory for the user-provided ReShade/DLSS add-on is in [the Phase 1 analysis](docs/phase-1-ac-odyssey-static-analysis.md). It records artifact hashes and verified PE metadata, and clearly marks the code paths that still need disassembly. No supplied mod binary is stored in this repository.

## The rendering cost, without FPS promises

Reducing both render dimensions reduces the number of source pixels quadratically: `render scale²`. At 70% width and 70% height, the source contains 49% as many pixels as the native-size image. That is a pixel-count comparison, **not** a prediction of GPU time or frame rate.

![Pixel-count comparison for several render scales; this is not a benchmark](assets/render-scale.svg)

A real result also depends on the game's CPU and GPU workload, memory traffic, post-processing, the cost of the scaler, synchronization, and whether the title is already resolution-limited. MetalScaler will report measured GPU effect time separately from whole-game frame time.

## The data requirement grows with the feature

![Input data and integration requirements for spatial scaling, temporal scaling, and frame interpolation](assets/input-requirements.svg)

A final color image can be enough for a spatial effect. Temporal reconstruction needs correctly interpreted history and per-frame signals such as motion and depth. Frame interpolation also needs appropriate frame scheduling, motion/depth inputs, and a UI strategy. A screenshot does not contain those resources.

## Research plan

![Evidence-first MetalScaler project plan](assets/roadmap.svg)

1. **Audit existing behavior.** Read the current DXMT implementation and configuration; record the exact input and output sizes, game settings, backend version, and effect cost in an isolated test bottle.
2. **State the gap.** Compare that result with the target game and the D3DMetal/FSR4-Mac integration pattern. Stop or change direction if existing tools already solve the stated need.
3. **Prototype only what is missing.** Use a standalone MetalFX experiment to answer a defined question such as texture format, color-space handling, or processing cost.
4. **Prove one reversible integration.** Only proceed if a backend offers a defensible resource and synchronization boundary. Keep an unprocessed-frame fallback and document a tested restore procedure.
5. **Expand from evidence.** Add profiles, UI, temporal reconstruction, or interpolation only after an end-to-end case is stable and measured.

The detailed [prior-art review](docs/research.md), [architecture notes](docs/architecture.md), [validation plan](docs/validation-plan.md), [scope decision](docs/decisions/0001-scope-and-first-milestone.md), and [roadmap](docs/roadmap.md) explain the assumptions and open questions.

## Current implementation

The only compiled code is a tiny C++20 static library that returns a development version string. There is no Metal or Objective-C++ code yet. This is intentional: the repository should not present a scaffold as a working graphics injector.

```text
include/metalscaler/   Public C++ header
src/                   Minimal scaffold implementation
assets/                Project mark and technical figures
docs/                  Prior-art research, architecture, and roadmap
```

Build the scaffold with CMake 3.24+ and a C++20 compiler:

```sh
cmake -S . -B build
cmake --build build
```

## Engineering rules

- Record the game, API, graphics backend, backend version, CrossOver/Wine version, macOS version, hardware, render size, and output size for each result.
- Query device and effect capabilities at runtime. Do not infer support from the Apple GPU model name alone.
- Preserve the original frame when an experiment is disabled or fails.
- Treat color format, color space, HDR, alpha, MSAA resolves, texture usage, resize, command-queue ownership, and presentation timing as explicit design inputs.
- Keep backend-specific code isolated. Do not assume a stable plug-in API exists because a backend uses Metal internally.
- Use a separate development build and test bottle. Do not patch an everyday CrossOver installation.
- Do not claim compatibility, latency, FPS uplift, or image-quality gains without reproducible measurements.
- Review upstream licenses and model provenance before reusing code, shaders, weights, or binaries.

## Project information

- **Suggested GitHub description:** Research into MetalFX integration for Windows games running through macOS compatibility layers.
- **License file currently present in this repository:** LGPL-2.1. Confirm this matches the intended project license before distributing releases or accepting outside contributions.

See the [contribution guide](CONTRIBUTING.md) and [security policy](SECURITY.md).
