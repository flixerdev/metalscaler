<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/banner-dark.svg">
  <img src="assets/banner.svg" width="100%" alt="MetalScaler — Graphics reconstruction research for macOS">
</picture>

# MetalScaler

MetalScaler explores temporal image reconstruction for Direct3D 11 games running on macOS through Wine and CrossOver. It investigates how existing TAA passes can supply color, depth, motion and projection jitter to native reconstruction backends, including MetalFX Temporal and native FSR through an experimental DXMT bridge.

**Earlier milestone — full-resolution in-game reconstruction and reduced synchronization overhead.** In the private Captain Spirit prototype, the shared CPU-upload optimization eliminated five steady-state blocking post-pass maps, improving submitted FPS by approximately **9.5% with MetalFX** and **19–20% with FSR 4.1.2 Lite** in clean paired tests at 720p input / 1080p output on Apple M4.

**Next priority:** command-buffer synchronization profiling, followed by sustained stability and additional game validation. The public repository remains a research scaffold; no playable experimental build is distributed.

[Latest research pre-release — v0.2.0-alpha.5](https://github.com/flixerdev/metalscaler/releases/tag/v0.2.0-alpha.5)

[Where to contribute](#where-to-contribute) · [Backend research](#backend-and-api-research) · [Architecture](docs/architecture.md) · [Research](docs/research.md) · [Validation plan](docs/validation-plan.md) · [Roadmap](docs/roadmap.md)

> [!NOTE]
> **Holiday break — December 19, 2026**
>
> I’m taking a few days off for the holidays. Development will resume after this short break. The project is not abandoned, and issues and pull requests remain welcome, although responses may be slower than usual.
>
> Following the break, I hope to make an early experimental alpha build available to developers, subject to further validation. The goal is to enable hands-on testing, reproducible feedback and community contributions to improve performance, stability and compatibility. This would be a developer-focused preview, not a stable or general-use release.
>
> Thank you for your support, and happy holidays!

## Development progress

<img src="assets/development-progress.svg" width="100%" alt="MetalScaler development roadmap">

![Roadmap progress](https://img.shields.io/badge/roadmap-82%25-238636?style=flat-square) ![Stage](https://img.shields.io/badge/stage-active%20research-0969da?style=flat-square) ![Target](https://img.shields.io/badge/target-D3D11%20%2F%20Apple%20Silicon-8250df?style=flat-square)

`████████████████░░░░` **82% — 9 of 11 milestones validated**

| Milestone | Status |
| --- | --- |
| Odyssey add-on static analysis | Complete |
| Standalone native FSR submission | Complete |
| GPU fence handoff | Complete |
| Controlled D3D11 → DXMT → FSR execution | Complete |
| Real TAA pass interception | Complete |
| Real motion vectors and projection jitter validation | Complete |
| Safe TAA output replacement and fallback | Complete |
| First real-game FSR4 display delivery and fallback | Complete |
| Full-resolution game presentation and upscaling validation in Captain Spirit | Complete |
| Odyssey runtime and performance validation | Planned |
| First stable public release | Planned |

Progress counts equally weighted roadmap milestones, not estimated engineering effort or game compatibility. Motion/jitter and fallback were validated in controlled samples; short-burst display delivery and fallback have additionally been verified in Captain Spirit. The roadmap now tracks that milestone separately from full-resolution game presentation. Full-resolution reconstruction and presentation have now been verified in the private Captain Spirit test path. This milestone does not establish stable release readiness, visual parity across all gameplay or broad compatibility. Controlled tests are not proof of working Odyssey integration. The [roadmap workflow](.github/workflows/roadmap-progress.yml) recalculates the badge, bar and metallic SVG dashboard whenever this README changes. Mark a milestone `Complete` after validation, or use `In progress` and `Planned` for unfinished work.

## Latest development — December 17, 2026 · 15:04 CET (UTC+1)

### TAA ingress optimization

The private Captain Spirit prototype now bypasses both TAA ingress staging reads when current-frame CPU upload snapshots are eligible. All 48 same-draw comparisons matched byte for byte. Cold start retained staging on frame one, then used uploads for the next 11 frames.

| Provider | Additional submitted FPS gain | Presented P95 before → after |
| --- | ---: | --- |
| MetalFX | +15.3–17.9% | 46.09–46.95 → 40.26–40.66 ms |
| FSR4 4.1.2 Lite | +14.3–15.5% | 43.87–44.17 → 37.98–39.07 ms |

Ingress CPU time fell from **4.97–5.33 ms to 0.014–0.016 ms/frame**. Eight sustained runs recorded **zero guard skips across 5,760 frames**. Stationary and moving temporal checks, exact accepted and forced-rejected pixels, resize recovery and same-process provider switching passed. Downstream post-pass maps occurred only at startup. Exact CPU present-fence wait was unavailable.

![TAA ingress benchmark](assets/taa-ingress-2026-12-17.svg)

These are additional gains against the already optimized post-pass path, not stock game TAA. Compounding the two stages suggests roughly +26–29% MetalFX and +36–39% FSR4 submitted FPS, but these are calculated estimates, not direct cumulative benchmarks. All bypasses remain opt-in. The earlier guard triggers remain unresolved despite clean latest runs.

Next: profile command-buffer boundaries and present synchronization, then duplicate 1080p post-processing GPU costs. Informal MetalFX implementation estimate: ~85%; the separate roadmap remains 9/11 milestones (82%).

[Research pre-release v0.2.0-alpha.5](https://github.com/flixerdev/metalscaler/releases/tag/v0.2.0-alpha.5)

## Earlier development — December 17, 2026

> **Full-resolution in-game temporal reconstruction and shared pipeline optimization.** The private Captain Spirit prototype now presents 1280 × 720 gameplay through a 1920 × 1080 drawable, with both MetalFX Temporal and native FSR 4.1.2 Lite exercised.

[Read the development pre-release — v0.2.0-alpha.4](https://github.com/flixerdev/metalscaler/releases/tag/v0.2.0-alpha.4)

### Performance — Apple M4

<picture>
  <img src="assets/benchmark-2026-12-17.svg" width="100%" alt="Paired MetalFX and FSR4 Lite results for submitted FPS, presented P95 and post-pass CPU time before and after the CPU-upload optimization">
</picture>

| Clean comparison | Submitted FPS | FPS change | Presented P95 | Post-pass CPU time/frame |
| --- | ---: | ---: | ---: | ---: |
| MetalFX · A | 21.11 → 23.46 | +11.1% | 50.40 → 45.50 ms | 6.019 → 0.017 ms |
| MetalFX · B | 21.63 → 23.33 | +7.9% | 47.92 → 44.84 ms | 5.954 → 0.016 ms |
| FSR4 Lite · A | 19.70 → 23.62 | +19.9% | 54.57 → 44.93 ms | 9.204 → 0.020 ms |
| FSR4 Lite · B | 19.86 → 23.71 | +19.4% | 52.79 → 44.50 ms | 9.197 → 0.021 ms |

**MetalFX:** +7.9–11.1% submitted FPS (approximately +9.5% comparing the two-pair means). **FSR 4.1.2 Lite:** +19.4–19.9%. These are paired improvements over the private staged-buffer path, **not** gains versus stock game TAA or a universal FPS prediction.

Method: isolated Captain Spirit D3D11/DXMT process, Apple M4, matching settings within each pair, 720p active input and 1080p drawable. Batching enabled in both treatments; CPU-upload substitution was the A/B variable. Each clean treatment delivered 720 guarded frames with zero skips; the collector used 569 drawable submission intervals per run. Opposite run orders reduce order bias. P95 measures presented frame intervals from drawable callbacks (lower is better). Separate guard-affected early runs were excluded from the effect estimate and are described below.

### What changed

- GPU-side validation reduced CPU validation-call time from 3.35 ms to 0.02 ms in an earlier experiment; that change alone mainly displaced waiting into the next buffer map.
- Batching reduces forced command submissions, but its standalone FPS effect was inconsistent.
- CPU upload snapshots replace five blocking post-pass maps in steady state. Each clean sustained upload run used 3,597 snapshots and three first-frame staging reads. Missing or unsupported snapshots retain the staged fallback.
- MetalFX post CPU staging/map cost fell from roughly 6.0 to 0.02 ms/frame; combined post and next ingress CPU time fell by 5.3–6.0 ms/frame. FSR4 post CPU cost fell from roughly 9.2 to 0.02 ms/frame while the next ingress wait remained effectively flat.
- Both providers preserve their GPU synchronization and history ownership. This optimization targets shared orchestration, not the reconstruction algorithms.

### Correctness and scope

| Check | Private test result |
| --- | --- |
| Accepted, rejected and recovered 1080p pixels | Exact against the corresponding reference outputs |
| Stationary and moving temporal clips | Passed sampled history and eight-phase jitter checks |
| Resize guard and recovery | Passed |
| MetalFX ↔ FSR4 switching | Passed |
| Sustained clean benchmark comparisons | Two paired comparisons per provider |

A guard-affected MetalFX upload run recorded 25 skips, with only 10 detailed reasons preserved. A separate staging-only FSR4 run reproduced both pre-existing guard classes with uploads disabled (two history mismatches and 20 pre-TAA color-view layout rejections). This establishes that uploads are not required to trigger these failures, not that uploads cannot influence their incidence. The exact triggers remain open. No correctness guard has been disabled.

### Current focus

1. Audit two TAA ingress constant-buffer reads: **4.87–5.57 ms/frame** of measured CPU wait remains.
2. Profile the remaining command-buffer boundaries (~4.6–4.8 starts/frame in clean upload runs).
3. Measure GPU cost of the duplicate 1080p motion-blur, tone-map and sharpen passes.
4. Extend stability, visual coverage and game compatibility testing.

Apple's [Game Porting Toolkit skills](https://github.com/apple/game-porting-toolkit), including the [MetalFX temporal reference](https://developer.apple.com/documentation/MetalFX/applying-temporal-antialiasing-and-upscaling-using-metalfx), inform the ongoing reference audit and integration work.

**Experimental status:** both batching and CPU-upload substitution remain opt-in in the private configuration. MetalFX integration is approximately **80%** complete as an informal engineering estimate, with substantial optimization and stability work remaining. The roadmap percentage above tracks separately defined milestones. No playable runtime, third-party binaries, proprietary game assets or private captures are distributed.

## Previous development — December 16, 2026

> **First real-game FSR4 display validation:** Captain Spirit (Direct3D 11 / DXMT) now delivers native FSR4 output through the experimental MetalScaler bridge.

[Read the latest pre-release — v0.2.0-alpha.3](https://github.com/flixerdev/metalscaler/releases/tag/v0.2.0-alpha.3)

- Stationary gameplay and camera pan: 12/12 delivered frames each.
- Disabled delivery preserved original rendering; injected invalid output triggered one fallback followed by 11 successful deliveries.
- Upstream FSR4Mac 4.1.2 Lite inference code and model weights are retained through a locally adapted fenced provider.
- Native Metal textures remain GPU-resident; the display handoff is backend-independent.

| Apple M4 timing (warm stationary trace, 12 frames) | Median |
| --- | ---: |
| FSR4 GPU compute | 5.535 ms |
| Checked resolve | 0.593 ms |
| Status-copy completion to consumer encoding (includes CPU scheduling) | 1.339 ms |

**Limitation at that checkpoint (superseded by the December 17 results):** 720p input is reconstructed into a complete 1080p HDR texture, then resolved back into the game's 720p post-processing path. Genuine 1080p presentation and sustained gameplay performance remain unverified. The diagnostic path still uses synchronous reads, staging copies and a final flush. These pass timings are not directly comparable to the earlier whole-command-buffer benchmarks below.

**Priority at that checkpoint:** MetalFX Temporal through the shared adapter, followed by full-resolution presentation, reduced synchronization overhead and comparative benchmarking.

## Earlier controlled-sample development — December 16, 2026

> **Research milestone:** Native FSR 4.1.2 Lite now reconstructs real 1280 × 720 MSAAFilter TAA inputs into a 1920 × 1080 output through the experimental DXMT bridge, delivered to the sample’s full-resolution tone mapper and swap chain.

[Read the full research pre-release — v0.2.0-alpha.2](https://github.com/flixerdev/metalscaler/releases/tag/v0.2.0-alpha.2)

### End-to-end temporal reconstruction

- Native-resolution and 720p-to-1080p reconstruction verified with real color, depth, motion and projection jitter.
- In the controlled MSAAFilter sample, normal rendering no longer requires synchronous diagnostic GPU readback; diagnostic readback remains optional. The Captain Spirit prototype still uses synchronous diagnostic reads.
- Original TAA is deferred and skipped on accepted FSR submissions. Rejected submissions preserve the original rendering path.
- Compatible resolve and history outputs are written together, with GPU fences and resource ownership preserved.
- Metal captures confirm FSR execution and downstream delivery. History and bloom still use 720p compatibility textures.

### Stability and correctness

| Test | Result |
| --- | --- |
| Consecutive frames at each resolution | 180/180 |
| Controlled motion comparisons after optimization | 320/320 byte-identical to the previous implementation |
| Extended run | 1,498/1,498 accepted submissions completed; two intentional fallback cases handled |
| Forced rejection | Pixel-exact original TAA resolve and final image |
| History reset, resize and restoration | Passed |
| Resource retirement, clean shutdown and Metal API validation | Passed |

Controlled projection motion covered two velocities, reversal and stopping. These comparisons establish equivalence to the prior implementation, not freedom from artifacts during natural gameplay. Local recovery archives were restored and offline verification reports reproduced.

### Performance — Apple M4

MSAAFilter, 1280 × 720 input / 1920 × 1080 output, FSR 4.1.2 Lite. Benchmarks used 210 frames with 30 warm-up frames excluded, as reported by the development tests.

| Median GPU command-buffer time | Before optimization | After optimization | Reduction |
| --- | ---: | ---: | ---: |
| Metal validation disabled | 11.392 ms | 10.945 ms | 3.9% |
| Metal validation enabled | 11.240 ms | 11.014 ms | 2.0% |

Presentation remained near 60 FPS. **No FPS improvement has been demonstrated.** The FSR path remains more expensive than native 1080p TAA in this lightweight sample (earlier validation-enabled baseline: 6.87 ms). FSR execution and its dependencies remain the largest measured reconstruction cost, approximately 5.21 ms; overlapping GPU pass timings must not be summed.

Earlier settled static-scene tests measured 36.79 dB PSNR against native 1080p TAA, compared with 34.68 dB for bilinear 720p TAA. Mean absolute error was worse, so quality results are mixed. Natural camera motion, game-specific performance and extended thermal testing remain open.

### First real-game candidate — Captain Spirit

The earlier Wine startup synchronization blocker was overcome in an isolated test environment. Subsequent captures validated real gameplay inputs, live FSR4 execution and short-burst display delivery as documented above. Full-resolution game presentation remained open at that checkpoint; the December 17 results supersede it.

**Distribution status:** Research only. The experimental bridge, binaries, captures and private recovery archives are not included in the public repository or release. No playable installation is available yet.

## Previous development — December 15, 2026

> **Research milestone:** Real TAA interception and downstream output replacement verified in MSAAFilter 1.01. Native FSR execution has separately been validated through DXMT. These paths have not yet been combined in Odyssey.

### Temporal interception

- A backend-independent core validates temporal inputs and tracks history resets. A backend can replace the original draw only after it commits output to the game’s GPU command stream.
- A controlled D3D11 test on native DXMT verified downstream pixels for replacement, fallback on missing jitter, and replacement on the next frame. The test used a simple GPU copy backend and sampled one diagnostic pixel after D3D11 mip generation. This exercises the delivery contract independently of FSR.
- **Real TAA pass verified in MSAAFilter 1.01.** ReShade API 20 identified the single-sample resolve at 1280 × 720, captured scene color, history and motion textures, and associated the depth texture from the earlier velocity pass. CPU-uploaded constants showed alternating ±0.125-pixel projection offsets and the corresponding jitter delta. A fixture backend suppressed one resolve draw and wrote a known marker. Diagnostic readback verified that the marker reached both the resolve target and the sample’s downstream history texture.
- An independent Odyssey observer builds against ReShade API 20. It reports shader fingerprints and candidate texture bindings. The game’s projection jitter, motion packing and live pass replacement still need verification. [Reference mod and permissions](https://www.nexusmods.com/assassinscreedodyssey/mods/466?tab=description)

- **Odyssey startup isolation.** With official ReShade 6.8.0 and the passive observer installed, Odyssey initialized D3D11 and registered the add-on, then exited with an access violation before ReShade logged a swapchain. With both files removed, the game started and remained running on D3DMetal. The next observer build also tracks render bindings on deferred D3D11 contexts and can report candidate jitter values from matching pixel shader constant buffers. Those candidates still need validation in Odyssey. ReShade-only attempts stopped in the launcher before D3D11 initialized, so they have not isolated the crash. The passive observer now also records deferred command-list order to check whether a submitted composite reads the TAA output. No Odyssey TAA draw has been confirmed.

### Native FSR frame submission

- **Verified in a standalone Metal harness.** An arm64 macOS process called FSR4Mac’s live V2 API directly and completed three FSR 4.1.2 INT8 Lite command buffers at 1280 × 720 input and output. MetalScaler Trace found the GPU capture, whose command stream contains a depth producer and an FSR encoder for each frame. The runtime library was built without MetalFX hooks or a MetalFX dependency. [FSR4Mac live API](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos/blob/ef6cb14b7b9170bc20df7bee17c4440540909869/src/live/fsr4_live.h)
- **Input formats exercised.** The harness used synthetic RGBA16F color, D32_FLOAT depth and RG16_SNORM motion, matching the formats expected from the single sample MSAAFilter resolve. The trace also shows a depth conversion pipeline in FSR4Mac. A follow-up capture shows a GPU post-processing pass sampling the FSR output on the same command buffer, with Metal validation enabled. Real motion, projection jitter, and output consumption remain to be verified in the D3D11 sample.
- **GPU fence handoff verified in the standalone harness.** An experimental FSR4Mac build took explicit input and output Metal fences around its compute encoder. Three 1280 × 720 frames completed with untracked textures and Metal API and shader validation enabled. A separate GPU capture recorded the depth producer, FSR encoder, and downstream reader. The test used the same command buffer throughout and performed no application CPU texture readback.
- **Verified from a controlled D3D11 application.** An opt-in arm64 Mach-O build of DXMT completed three native-resolution FSR 4.1.2 frames at 1280 × 720 with Metal API validation enabled. D3D11 generated the color, depth, and motion textures. The GPU trace shows the DXMT input fence pass, FSR encoder, output fence pass, and D3D11 mip generation in sequence for each frame. The path submits the D3D11 resources directly through DXMT and uses no DLSS, NGX, NVAPI, MetalFX scaler, or application CPU texture readback.
- **Earlier controlled test (December 15).** The controlled test uses a moving rectangle, uniform depth, and zero projection jitter. It creates its resolve target with D3D11 UAV binding so FSR can write to it directly. At that stage, real TAA input validation and output consumption were still pending; the December 16 MSAAFilter results above supersede those sample limitations. Odyssey remains untested with native FSR. [DXMT encoder](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/dxmt/dxmt_context.cpp#L1195-L1216)

### MSAAFilter/ReShade test status

A D3DMetal test session captured ReShade startup and swapchain diagnostics from MSAAFilter. ReShade created its runtime and emitted the expected D3D11 factory warning; the capture contained 147 ReShade events, two DXGI library load messages and two grouped warnings. This confirms log collection in the test bottle. It does not yet verify the TAA resolve inputs: the current run did not load the probe add-on, and no texture formats, motion vectors or jitter values were captured. No NGX calls or GPU capture are claimed. See [the test record](docs/testing/msaa-filter-reshade.md).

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

## Backend and API research

The first decision is where to integrate. A swapchain exposes the image headed for presentation. An engine’s upscaler call can expose earlier inputs, including motion vectors and depth. The distinction determines which experiments are possible.

<details>
<summary>Explore backend implementations, configuration and texture requirements</summary>

### DXMT and spatial scaling

[DXMT](https://github.com/3Shain/dxmt) translates Direct3D 10 and 11 to Metal. Its [swapchain implementation](https://github.com/3Shain/dxmt/blob/main/src/d3d11/d3d11_swapchain.cpp) already includes a MetalFX spatial path. The [customization guide](https://github.com/3Shain/dxmt/blob/main/docs/CUSTOMIZATION.md) describes two separate controls.

| Setting | Where it belongs | Effect |
| --- | --- | --- |
| `DXMT_METALFX_SPATIAL_SWAPCHAIN=1` | Process environment | Requests MetalFX spatial scaling on the output swapchain. |
| `d3d11.metalSpatialUpscaleFactor = 1.5` | [dxmt.conf](https://github.com/3Shain/dxmt/blob/main/dxmt.conf) | Example multiplier for each output dimension. The documented range is 1.0–2.0, with 2.0 as the default. |

For a 1280 × 720 swapchain, a 1.5× multiplier gives a nominal 1920 × 1080 output. The game still chooses its internal render resolution. If it already upscales to 1920 × 1080 before presenting, the same multiplier would target 2880 × 1620. That distinction is why we need actual texture dimensions at each stage.

### FSR4 Native macOS and D3DMetal

[FSR4 Native macOS](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos) implements FSR 4 in Metal. Its [Objective-C integration](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos/blob/main/hook/fsr4_metalfx.m) intercepts scaler creation through `MTLFXTemporalScalerDescriptor`. That approach depends on a compatible path reaching the descriptor in the first place. A game that presents only a finished color image may never reach it.

The [CrossOver architecture notes](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos/blob/main/docs/FSR402_ARCHITECTURE.md) describe version-specific behavior. The [hardware notes](https://github.com/UzenUPoZiTiV4ik/fsr4-native-macos/blob/main/docs/HARDWARE.md) distinguish physical M5 measurements from estimates for earlier chips. Switching neural backends on the same GPU cannot establish performance on another GPU family.

### OptiScaler and engine inputs

[OptiScaler](https://github.com/optiscaler/OptiScaler) routes supported upscaler requests to alternative implementations. Its relevance here is the information available at the call site. A motion texture alone tells us little until we know its resolution, direction, units, and whether it includes camera jitter. A useful compatibility report identifies the game build, graphics API, input interface, and selected implementation separately.

### MetalFX resource requirements

For a standalone [MetalFX](https://developer.apple.com/documentation/metalfx) experiment, first query device support at runtime. Then document how each input reaches the scaler.

| Resource | What to establish |
| --- | --- |
| Color and output | Pixel format, texture usage, alpha convention, color space, HDR transfer function, exposure and MSAA resolve point. |
| Depth and motion | Depth range and reversal, vector sign and scale, active render dimensions and any subrectangle offsets. |
| Temporal history | Jitter origin and units, reset behavior on a camera cut, resize or resolution change. |
| Command submission | Which queue owns the work, when the producer finishes writing, when the consumer reads, and how long each texture stays alive. |

### DXVK and MoltenVK

[DXVK](https://github.com/doitsujin/dxvk) translates Direct3D to Vulkan. [MoltenVK](https://github.com/KhronosGroup/MoltenVK) implements Vulkan over Metal. A Vulkan image handle alone gives a Metal pass no ownership or scheduling guarantees. A proposed interop path should identify how it obtains the underlying texture, orders GPU access across the two APIs, and prevents reuse until the final reader finishes.

These projects are independent of MetalScaler. See the [prior-art review](docs/research.md) for additional sources and implementation constraints.

</details>

## Assassin’s Creed Odyssey case study

The proposed experiment starts at native resolution to isolate temporal reconstruction. If that works, the next step is to lower the game’s render scale and compare the reconstructed image with the native baseline.

![Proposed, unverified path from D3D11 frame inputs through an NGX request and D3DMetal to MetalFX.](assets/proposed-path.svg)

The [static analysis of the ReShade add-on](docs/phase-1-ac-odyssey-static-analysis.md) maps registered callbacks, traces the lookup of `NVSDK_NGX_D3D11_Init_ProjectID`, and identifies parameter writes for color, output, depth, motion, jitter and reset. Those findings describe the add-on binary. They leave three runtime questions open.

1. Which NGX core does the process load, and does initialization succeed on the selected D3D11 device?
2. Which textures reach feature evaluation, and do their dimensions and conventions match the scaler’s expectations?
3. Can a capture confirm temporal reconstruction and correct presentation at 100% render scale before trying a lower scale?

A resolved export alone cannot establish that a feature was created or that a frame reached MetalFX.

## Research plan

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/roadmap-dark.svg">
  <img src="assets/roadmap.svg" width="100%" alt="Plan to establish a baseline, identify a gap, isolate a MetalFX operation, verify fallback and measure before expanding.">
</picture>

The [first milestone](docs/decisions/0001-scope-and-first-milestone.md) is to characterize existing behavior. If a backend already meets the target use case, document the configuration and its limits. If a gap remains, isolate it in a small MetalFX experiment before attempting an integration. Keep backend-specific code separate and preserve the original frame when an effect fails or is disabled.

### ReShade integration testing

[ngxGym](https://github.com/NIGos/ngxGym) is NIGos’s scriptable host for testing ReShade add-ons that use NGX. MetalScaler plans to use its D3D11 host to exercise native resolution, upscaling, resize and feature recreation before testing Odyssey. The macOS setup needs to route NGX to the selected backend. The upstream test suite targets NVIDIA hardware and `dlss5-bridge`, so its results do not establish MetalScaler compatibility.

## Where to contribute

The following questions guide the next round of experiments. Reproducible findings are welcome, including failed attempts.

| Area | Open question | Useful evidence |
| --- | --- | --- |
| D3D11 and DXMT | Does changing the game resolution change the source texture, the swapchain, or both? | A paired capture with the same scene and output mode. Include the drawable size and whether the HUD was scaled. |
| Wine and CrossOver | Which translation path actually ran? | A short, redacted loader or backend log with the relevant module names and exact versions. |
| Metal and GPU debugging | Can the scaler read the inputs before the game reuses them? | An annotated command sequence showing producer, synchronization, scaler and presentation. |
| Temporal reconstruction | Does history stay aligned through motion and resets? | A repeatable camera pan, cut or resize with the jitter and vector conventions recorded. |

Use an isolated development bottle and document how to restore it. Record the Mac model, chip, memory, power mode, macOS build, game build, graphics settings, API, wrapper and backend revisions. Include the scene, display mode, refresh rate and HDR state. Remove personal paths and identifiers from excerpts.

For timing reports, warm the shader cache first. Alternate baseline and candidate runs, keep the scene fixed, and report the sample count, duration and measurement tool. Separate GPU pass time from whole-frame time. A failed run is useful if it identifies the last successful operation and the first error.

See the [validation plan](docs/validation-plan.md) and [contribution guide](CONTRIBUTING.md). Link to upstream code and identify the origin and license of any proposed shader or model. Keep proprietary binaries and game assets out of submissions.

## Build the research library

Use CMake 3.24 or newer and a C++20 compiler.

```sh
cmake -S . -B build
cmake --build build
```

The build produces the research scaffold `metalscaler_core` static library, not the private experimental upscaling implementation. The [public header](include/metalscaler/version.hpp) and [implementation](src/version.cpp) define its current scope.

[Contributing](CONTRIBUTING.md) · [Security](SECURITY.md) · [LGPL 2.1](LICENSE)


## MetalScaler Trace

[MetalScaler Trace (mstrace)](tools/mstrace/README.md) is a local Python CLI for recording CrossOver, Wine, ReShade, NGX, NVAPI, DXMT and D3DMetal diagnostics. It preserves raw logs locally and creates concise, redacted summaries. Install it with:

```sh
mkdir -p ~/.local/bin
ln -s /path/to/MetalScaler/tools/mstrace/mstrace.py ~/.local/bin/mstrace
chmod +x /path/to/MetalScaler/tools/mstrace/mstrace.py
```

Start a test session with `mstrace start --backend d3dmetal --dlss on --bottle Steam`; use `mstrace live`, `mstrace errors`, and `mstrace summary` while testing, then `mstrace stop`. Full command reference and data handling notes are in the tool README.
