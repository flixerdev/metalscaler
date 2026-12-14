<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/banner-dark.svg">
  <img src="assets/banner.svg" width="100%" alt="MetalScaler — Graphics reconstruction research for macOS">
</picture>

# MetalScaler

MetalScaler investigates how Windows games running through Wine and CrossOver on macOS could use MetalFX for image reconstruction. The first question is where a Direct3D 11 renderer exposes the textures and timing information a temporal scaler needs.

**Research status** — The public code builds a small C++20 library that reports a version string. There is no released app or live frame processing yet. Game compatibility and performance remain unverified.

[Architecture](docs/architecture.md) · [Research](docs/research.md) · [Validation plan](docs/validation-plan.md) · [Roadmap](docs/roadmap.md)

## macOS app concept

**Early UI concept showing planned functionality.** The proposed calculator would show how changing render scale affects source resolution and pixel count. The mockup uses an example output of 2560 × 1440.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/app-concept-dark.svg">
  <img src="assets/app-concept-light.svg" width="100%" alt="Early UI concept for a planned render scale calculator. At 70% scale, a 2560 × 1440 output uses a 1792 × 1008 source.">
</picture>

View the mockup in [light](assets/app-concept-light.svg) or [dark](assets/app-concept-dark.svg) appearance.

## Render scale and pixel count

At 70% scale, each dimension is multiplied by 0.7. A 2560 × 1440 output contains 3,686,400 pixels. The corresponding 1792 × 1008 source contains 1,806,336 pixels, or **49%** of the output area.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/render-scale-dark.svg">
  <img src="assets/render-scale.svg" width="100%" alt="At 100%, 85%, 70% and 50% render scale, the source contains 100%, 72.25%, 49% and 25% of the output pixels.">
</picture>

Pixel count alone cannot predict frame rate. A useful comparison must account for the game’s CPU workload, memory traffic, synchronization, and the time spent reconstructing the image.

## Where reconstruction could run

A graphics backend owns the translated resources and decides when commands run. Even when two paths both end in Metal, the code that accesses a texture or schedules a pass can differ.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/graphics-path-dark.svg">
  <img src="assets/graphics-path.svg" width="100%" alt="Direct3D 11 can reach Metal through DXMT, D3DMetal, or DXVK followed by Vulkan and MoltenVK.">
</picture>

A spatial scaler can operate on one color image. A temporal scaler also needs data from earlier frames and a consistent interpretation of depth, motion and projection jitter. Frame interpolation adds a presentation problem. The renderer must decide when to show the generated frame and how to handle the game interface.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/input-requirements-dark.svg">
  <img src="assets/input-requirements.svg" width="100%" alt="Typical inputs for spatial scaling, temporal reconstruction and frame interpolation.">
</picture>

### Related work

| Reference | What it helps us investigate |
| --- | --- |
| [MetalFX](https://developer.apple.com/documentation/metalfx) | Which textures and per-frame parameters a native effect requires. |
| [DXMT](https://github.com/3Shain/dxmt) | How swapchain scaling relates to a game’s internal render resolution. |
| [FSR4 Native macOS](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos) | How a replacement scaler can fit into an existing D3DMetal path. |
| [OptiScaler](https://github.com/optiscaler/OptiScaler) | How an upscaler interface can expose resources from the game engine. |
| [DXVK](https://github.com/doitsujin/dxvk) and [MoltenVK](https://github.com/KhronosGroup/MoltenVK) | How a Vulkan translation step changes the route to Metal. |

These projects are independent of MetalScaler. The [Assassin’s Creed Odyssey case study](docs/phase-1-ac-odyssey-static-analysis.md) examines a ReShade add-on through static analysis. In-game behavior still needs verification.

## Research plan

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/roadmap-dark.svg">
  <img src="assets/roadmap.svg" width="100%" alt="Plan to establish a baseline, identify a gap, isolate a MetalFX operation, verify fallback and measure before expanding.">
</picture>

The [first milestone](docs/decisions/0001-scope-and-first-milestone.md) starts with existing backend behavior. For each experiment, record the game, hardware, software versions, graphics API, backend, and input and output sizes. Measure GPU effect time separately from whole-frame time. Verify that disabling the experiment restores the original rendering path.

## Build the research library

Use CMake 3.24 or newer and a C++20 compiler.

```sh
cmake -S . -B build
cmake --build build
```

The build produces the `metalscaler_core` static library. The [public header](include/metalscaler/version.hpp) and [implementation](src/version.cpp) define its current scope.

[Contributing](CONTRIBUTING.md) · [Security](SECURITY.md) · [LGPL 2.1](LICENSE)
