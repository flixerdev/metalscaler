# Ecosystem research notes

These notes distinguish established platform capabilities and third-party project claims from MetalScaler work that remains to be demonstrated. Check upstream documentation before committing to an implementation because APIs, project status, and hardware support can change.

## Native Apple graphics APIs

### MetalFX spatial scaling

MetalFX spatial scaling is the initial API candidate because it processes a color image without requiring per-game depth and motion-vector integration. A standalone prototype should verify input/output formats, color-space handling, resizing, runtime availability, latency, and image quality before any compatibility-layer work begins.

### MetalFX temporal scaling and interpolation

Temporal scaling and frame interpolation require a more involved resource and scheduling model than a finished-frame filter. MetalFX exposes temporal scaler and frame-interpolator interfaces, but API presence does not mean an arbitrary translated game can provide the necessary textures or presentation behavior. Confirm supported OS/device capability at runtime and study Apple's documented workflow before designing the integration.

References: [MetalFX documentation](https://developer.apple.com/documentation/metalfx), [temporal scaler base](https://developer.apple.com/documentation/metalfx/mtlfxtemporalscalerbase), [frame interpolator descriptor](https://developer.apple.com/documentation/metalfx/mtlfxframeinterpolatordescriptor), [Metal feature-set tables](https://developer.apple.com/metal/Metal-Feature-Set-Tables.pdf).

## Related projects

### FSR4 Native macOS

[FSR4 Native macOS](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos) describes a native Metal implementation of FSR 4 and a CrossOver integration path that redirects supported DLSS use through D3DMetal. This is a valuable implementation and integration reference. Its README and hardware notes currently describe newer feature and hardware paths than MetalScaler has implemented. In its hardware notes, physical performance measurements are reported on M5, while M1–M4 timings are explicitly unmeasured. MetalScaler should not reuse its numbers as predictions for the Mac mini M4 target.

The project's setup documentation also describes changes to CrossOver/D3DMetal components. This reinforces the need for isolated copies, version-specific procedures, backups, and a tested restore path in any future experiment. MetalScaler will not modify an everyday CrossOver installation as part of normal development.

### OptiScaler

[OptiScaler](https://github.com/optiscaler/OptiScaler) is a Windows middleware reference for replacing supported in-game upscaler interfaces and managing selected frame-generation paths. Its approach depends on compatible game/backend inputs in many cases, which is an important distinction from the broader goal of processing a final color texture. It is an architectural reference, not a directly portable implementation.

### DXMT and Apple's Game Porting Toolkit

[DXMT](https://github.com/3Shain/dxmt) implements Direct3D 10/11 over Metal for macOS/Wine. It is a candidate codebase for understanding resource translation and presentation lifecycle. Repository access or a translated Metal resource does not itself establish a stable interception contract.

[Apple's Game Porting Toolkit](https://github.com/apple/game-porting-toolkit) provides relevant porting resources. Backend choice, supported game API, and CrossOver/Wine versions must be recorded for every experiment.

## FSR terminology and scope

FSR is a family of AMD technologies, not one interchangeable backend. Spatial FSR, temporal FSR versions, and frame-generation components have different input requirements and distribution conditions. FSR4 Native macOS is a separate community project; its existence does not make FSR4 a MetalFX feature or establish that its implementation can be incorporated into MetalScaler. Review each upstream license and model/binary provenance before considering reuse.

## Questions to resolve before backend integration

- Can the chosen backend expose a color texture before presentation without forking unsafe internal behavior?
- Can the processed output be returned on the correct device, queue, and frame boundary?
- How are resize, HDR/SDR, color space, multisampling, and drawable changes handled?
- What is the runtime capability floor for the target scaler on each Apple GPU family and macOS release?
- Does image processing leave enough GPU headroom to benefit the game?
- How can a failed effect cleanly fall back to the original frame?
- What is the simplest fully reversible integration route for the specific backend version?

## Evidence policy

Project claims should link to upstream documentation or a reproducible local measurement. Benchmarks must identify hardware, OS, application/backend version, render/output size, measurement method, and whether the number is GPU processing time or full-game frame rate. Do not compare unlike measurements or generalize an M5 result to M1–M4.
