# Prior-art review and technical findings

**Review date:** 2026-12-14. Upstream projects change; verify the cited configuration, source, release, and API availability before each implementation milestone. This document distinguishes upstream-documented behavior from MetalScaler hypotheses.

The [MFG-Unlocker source review](research/mfg-unlocker.md) traces D3D11 scene discovery, temporal replacement and presentation against the later Odyssey experiments. See the [handoff](handoff.md) for the current baseline.

## 1. Graphics paths are not interchangeable

On macOS, a game's Direct3D calls may pass through different translation stacks. The path determines which resources and synchronization objects are visible to a potential effect:

| Game API | Common candidate path | Resource boundary to investigate |
|---|---|---|
| D3D10/11 | DXMT → Metal | DXMT owns D3D objects and translates them into Metal. It already has a swapchain-level MetalFX spatial scaler. |
| D3D11/12 | D3DMetal → Metal | D3DMetal owns translation and presentation. A third-party replacement of a scaler interface is a backend-specific technique, not a generic external hook. |
| D3D9/10/11 | DXVK → Vulkan → MoltenVK → Metal | A Vulkan application boundary is not automatically a Metal `MTLTexture` boundary. Explicit interop, image ownership, and synchronization would need proof. |

CrossOver lets users select different graphics backends, and support varies by game. A result from one path must not be generalized to the others. See [CodeWeavers' backend descriptions](https://support.codeweavers.com/advanced-settings-in-crossover-mac) and the [MoltenVK project](https://github.com/KhronosGroup/MoltenVK).

## 2. DXMT already has a spatial swapchain path

DXMT's [configuration file](https://github.com/3Shain/dxmt/blob/main/dxmt.conf) and [customization guide](https://github.com/3Shain/dxmt/blob/main/docs/CUSTOMIZATION.md) document:

```ini
DXMT_METALFX_SPATIAL_SWAPCHAIN=1
d3d11.metalSpatialUpscaleFactor = 1.5
```

The guide says the environment variable enables the MetalFX spatial effect on the output swapchain and defaults to a 2× output; the factor can be set from 1.0 to 2.0. The config describes the factor as multiplying the swapchain width and height. In `src/d3d11/d3d11_swapchain.cpp`, DXMT selects its spatial-scaler swapchain when the variable is enabled and the Metal device reports spatial-scaler support. This is a useful D3D11 baseline, and it changes the project's work order: test and characterize this path before writing another spatial-scaling pass. See the [swapchain implementation](https://github.com/3Shain/dxmt/blob/main/src/d3d11/d3d11_swapchain.cpp).

The factor is an output-size control, not a game-engine dynamic-resolution controller. It does not decide which internal resolution the game renders. If the game continues to render at display resolution, scaling the output above that size increases output work; it does not create the intended lower-resolution input. A user-selected lower game resolution may produce a different result, but that behavior needs to be measured with the target title and windowing mode. The upstream [DXMT customization guide](https://github.com/3Shain/dxmt/blob/main/docs/CUSTOMIZATION.md) and a pinned DXMT revision are the appropriate sources for a reproducible baseline.

**MetalScaler implication:** the first milestone should be a controlled DXMT evaluation, not an assumption that MetalFX spatial scaling is missing. Record whether the game's selected resolution becomes the swapchain input, whether output sizing matches the display, whether the UI is scaled with the image, and what performance/quality change is actually observed.

## 3. FSR4 Native macOS demonstrates a narrower D3DMetal route

The [FSR4 Native macOS README](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos) describes a native Metal implementation of FSR 4 and a CrossOver route that replaces a supported DLSS/MetalFX temporal-scaler path. In its [hook source](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos/blob/main/hook/fsr4_metalfx.m), it swizzles `MTLFXTemporalScalerDescriptor` creation. That is a concrete Objective-C runtime interception of a known API boundary after D3DMetal has translated the game's request; it is not equivalent to capturing every game's final image. Its [CrossOver architecture notes](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos/blob/main/docs/FSR402_ARCHITECTURE.md) describe version-dependent D3DMetal handling. The project is valuable prior art, but its integration technique is backend- and interface-specific.

The upstream [hardware notes](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos/blob/main/docs/HARDWARE.md) say its physical timings are measured on M5 and do not provide measured M1–M4 timings. Those results cannot be presented as an M4 performance forecast. The same notes emphasize that backend choice and model route affect results. MetalScaler should report its own measurements on the actual target machine.

The installation path described upstream may patch or redirect D3DMetal components depending on CrossOver version. That is a strong reason for an isolated development copy, an exact version record, a byte-for-byte backup, a restore command, and a post-restore verification step. MetalScaler does not instruct users to modify their daily CrossOver installation.

## 4. OptiScaler is interface substitution, not arbitrary screenshot processing

[OptiScaler](https://github.com/optiscaler/OptiScaler) describes its central model as intercepting an upscaler interface already called by a game and redirecting that interface to a selected backend. Its supported inputs and APIs differ by DirectX/Vulkan path, and its [compatibility list](https://github.com/optiscaler/OptiScaler/wiki/compatibility-list) records title-specific issues and workarounds.

The reusable lessons are operational: keep a compatibility matrix, record the game's input mode, separate input and output backends, and treat game/version quirks as first-class data. The implementation is Windows-oriented and is not a drop-in MetalScaler dependency.

## 5. MetalFX inputs and frame placement

Apple's [MetalFX API documentation](https://developer.apple.com/documentation/metalfx) and [WWDC25 integration session](https://developer.apple.com/videos/play/wwdc2025/211/) describe different integration demands for each effect:

- **Spatial scaler:** a source color texture and a destination texture at the requested size. This is the least demanding candidate for a standalone experiment.
- **Temporal scaler:** color, depth, and motion textures plus correct interpretation of motion-vector scale and direction, jitter offsets, depth convention, exposure, and temporal history. The effect belongs at a specific point in the rendering sequence; a final post-processed screenshot may no longer correspond to those inputs.
- **Frame interpolator:** two rendered frames plus motion and depth data, with a policy for UI and a presentation loop that interleaves original and generated frames at steady intervals. It adds scheduling and latency constraints on top of image reconstruction.

The [temporal scaler reference](https://developer.apple.com/documentation/metalfx/mtlfxtemporalscalerbase) exposes separate texture formats, usage requirements, offsets, dimensions, and per-frame parameters. Passing a texture with a plausible pixel format is not enough; the dimensions and coordinate conventions must match the descriptor and frame that produced it. Apple's [WWDC22 walkthrough](https://developer.apple.com/videos/play/wwdc2022/10103/) says spatial scaling expects anti-aliased color and works best with tone-mapped perceptual input; its temporal path runs before post-processing and requires the current frame's color, motion, and depth plus correct jitter, motion-vector scale/direction, reversed-depth state, and history resets. The [WWDC25 session](https://developer.apple.com/videos/play/wwdc2025/211/) covers frame interpolation after tone mapping, UI handling, and pacing.

Runtime availability must be checked through the relevant descriptor/device support query. A symbol present in an SDK does not mean every Mac GPU and macOS release supports the same effect. Keep device capability discovery in the eventual adapter, not in a hard-coded product matrix.

## 6. Pixel count is useful math, not a performance result

For a linear render scale `s` in both dimensions:

```text
source pixel ratio = s × s
```

At `s = 0.70`, a 2560×1440 output could be fed from 1792×1008 (about 1.81 million source pixels versus 3.69 million output pixels). This reduces rasterized source-pixel count by 51%. It does not imply a 51% frame-time reduction: CPU work, geometry, fixed costs, bandwidth, overdraw, effects, and the upscaler remain. A valid performance result needs a matched baseline and measurements of both whole-frame timing and the effect pass.

## 7. Questions that decide whether MetalScaler should exist

1. Does DXMT's current spatial-swapchain path solve the target game when the game is configured at a lower resolution?
2. Which required behavior is absent: automatic scale control, aspect/resize handling, quality controls, profiles, measurements, or another backend?
3. Is that behavior a product layer around existing backend controls, or does it require a new graphics hook?
4. For D3DMetal, is the supported DLSS/MetalFX temporal interface sufficient, or is a broader final-color path genuinely necessary?
5. Can a chosen integration point preserve backend resource ownership and queue synchronization without maintaining a fragile binary patch?
6. What is the least invasive reversible experiment that can answer the question on the M4 target?

If existing tools satisfy the target, document that result and do not duplicate them. If no stable extension boundary exists, narrow the project to a research harness, profile manager, or upstream contribution rather than claiming universal injection.

## References

- [DXMT repository](https://github.com/3Shain/dxmt), [configuration](https://github.com/3Shain/dxmt/blob/main/dxmt.conf), [customization guide](https://github.com/3Shain/dxmt/blob/main/docs/CUSTOMIZATION.md)
- [FSR4 Native macOS](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos), [architecture](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos/blob/main/docs/FSR402_ARCHITECTURE.md), [hardware notes](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos/blob/main/docs/HARDWARE.md)
- [OptiScaler](https://github.com/optiscaler/OptiScaler), [compatibility list](https://github.com/optiscaler/OptiScaler/wiki/compatibility-list)
- [Apple MetalFX](https://developer.apple.com/documentation/metalfx), [temporal scaler](https://developer.apple.com/documentation/metalfx/mtlfxtemporalscalerbase), [WWDC22 temporal upscaling](https://developer.apple.com/videos/play/wwdc2022/10103/), [WWDC25 frame interpolation](https://developer.apple.com/videos/play/wwdc2025/211/)
- [CodeWeavers CrossOver graphics backends](https://support.codeweavers.com/advanced-settings-in-crossover-mac), [DXVK](https://github.com/doitsujin/dxvk), [MoltenVK](https://github.com/KhronosGroup/MoltenVK)
