# Architecture and implementation constraints

## Implemented code

The current C++ library exports a development version string. It has no Metal device, texture, shader, backend hook, frame scheduler, profile loader, or UI. The sections below are a design investigation, not a description of working code.

## First decision: reuse, extend, or build

Before adding a MetalFX scaler, characterize DXMT's existing MetalFX spatial swapchain option. If it covers the actual target scenario, a separate scaler would add maintenance without capability. Then evaluate whether the remaining requirement belongs in a settings/profile layer or requires backend integration. See [prior-art research](research.md).

## Candidate boundaries

A future implementation may need three separate modules, but the project should not commit to these public interfaces until a real use case and backend contract are known:

1. **Policy/configuration:** per-title settings and feature selection. This layer should not own GPU resources.
2. **Backend adapter:** obtains frame resources and returns the processed result at a documented point in the backend lifecycle. An adapter is backend- and version-specific; there is no assumed cross-backend ABI.
3. **Effect implementation:** MetalFX or a separately licensed/custom effect. It consumes validated texture metadata and reports whether processing succeeded.

A SwiftUI front end is downstream of a stable configuration model. It is not a prerequisite for proving the rendering path.

## Spatial-effect contract to investigate

For a possible MetalFX spatial adapter, record and validate at least:

- Metal device identity and runtime spatial-scaler support;
- input/output texture dimensions, formats, usage flags, sample count, and color-space/HDR behavior;
- source and output lifetime, aliasing rules, and who owns allocation;
- command queue and command buffer ownership, ordering, fences/events, and whether the backend awaits completion before present;
- drawable resize, game resolution changes, windowed/full-screen transitions, and device loss;
- whether the swapchain path already applies scaling, avoiding double processing;
- pass GPU duration, whole-frame timing, and a way to bypass the effect.

Do not create expensive effect objects per frame. Reconfiguration should follow device, format, or size changes where the API requires it. Preserve an unprocessed path if the effect is unavailable, returns an error, or exceeds a defined budget.

## Temporal effects are a separate project stage

Apple’s integration guidance places spatial scaling after tone mapping and before later presentation/UI work in its sample pipeline; temporal scaling belongs earlier, before post-processing, because later effects can alter the temporal reconstruction inputs. A backend hook that only sees a final presented image may miss the appropriate insertion point or may include UI in the image.

A temporal scaler needs more than a color surface: depth convention, motion-vector direction and scale, jitter, exposure, history invalidation, and per-frame resource identity all matter. Scene cuts, resolution changes, camera changes, transparent particles, and HUD composition can invalidate assumptions. A generic capture hook generally does not know those semantics.

Frame interpolation adds a second problem: deciding how original and generated frames are queued and presented. UI composition, clock selection, frame intervals, back-pressure, and input latency belong to the design. A shader that blends or warps two screenshots is not a complete frame-generation pipeline.

## Backend safety

- Keep backend experiments in a separate checkout and test bottle.
- Pin the upstream commit and wrapper version used in each test.
- Prefer a documented public extension point or an upstream-supported configuration.
- If binary patching is ever unavoidable, make it opt-in, verify the expected binary before patching, preserve an exact backup, abort on mismatch, and test restore before installing the patch.
- Never treat `MTLTexture` visibility as proof that the backend permits replacement or that a command buffer can be safely inserted.

## Measurement model

Report at least: GPU pass duration, game frame-time distribution, present interval distribution, source/output dimensions, render backend, and image-quality captures from a fixed scene. Record warm-up and shader compilation separately. Compare the same game save/scene, graphics settings, resolution, and power mode. A single FPS counter is not sufficient to attribute a gain to upscaling.
