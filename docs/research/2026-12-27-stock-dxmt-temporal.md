# Odyssey temporal replay with stock DXMT · 27 December 2026

**Decision.** Continue with a single-stream stock NGX shadow adapter. Keep the private path as the reference. The bridge produced real reconstructed pixels. A successful evaluation can still leave stale output, and separate feature handles did not isolate history. Require a current-frame fallback at execution before changing the visible game route.

The starting commit was [6933d252a2709d0e42866a4858410637fbc55d5c](https://github.com/flixerdev/metalscaler/commit/6933d252a2709d0e42866a4858410637fbc55d5c). The [architecture investigation](2026-12-27-metalfx-architecture.md) established the API and synthetic flat-field baseline. The private observer reference was `adec5b21c016b05e72d5f4e2c729d907bf160104`. The trials used an M4 with 16 GB on macOS 27.2.1, x64 D3D11 under FEX and the arm64 Wine loader. Stock used CrossOver Preview 20261223, build 41531. The private reference used the archived 20261211 build 41428 with the Scale70 geometry change and MetalFX selected. The comparison includes runtime and descriptor differences.

## Capture and replay

The archived shadow files contained three 64×64 output tiles and reference samples on four frames. The FG files paired real and generated drawables. The Scale70 traces recorded timings and screenshots. None supplied a consecutive set of full normalized planes. I made a separate copy of the isolated bottle and added a bounded diagnostic capture to the existing observer. The original lab and the capture clone now match the saved INI and three stock DLL hashes. The game used Low AA, SDR and 1920×1080 output. The observer checked shader identity, list order, resource generations, geometry and epoch. It copied the pre-reconstruction inputs and native RT0, then ran the existing normalization shader. It saved the planes after dispatch and before any temporal evaluation. The capture ran with the original game composite and native resolves.

Each replay used the same saved bytes in two independent processes. The input planes were RGBA16F linear color with alpha one, R32F reversed depth and RG16F motion in input pixels. The output was RGBA16F at 1920×1080. The private path used the existing 88-byte descriptor, Submit.dll and fenced MetalFX host. The stock path used D3D11 NGX feature 1 with flags 11, quality 2, full input subrect, unit motion scale and pre-exposure, no exposure texture, recorded b6 jitter and reset on the first frame. The diagnostic copied each result to staging and read every row using the mapped pitch. There was no swapchain in the replay.

## Output comparison

Compare the three linear RGB channels at all 2,073,600 output pixels per frame. MAE is the mean absolute channel difference across pixels and frames. Peak is the largest individual channel difference. The native reference is the game's own resolve and can differ in filtering and history. It provides a useful diagnostic, especially for transfer, without defining ground truth.

| Game input | Frames | Stock vs private MAE | Peak | Channels differing by more than 0.01 | Pixels with any channel differing by more than 0.01 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1608×904 | 24 | 0.000339 | 0.4871 | 501,619 / 149,299,200 | 226,109 / 49,766,400 |
| 1128×640 | 24 | 0.0000491 | 0.0558 | 3,013 / 149,299,200 | 1,225 / 49,766,400 |

At 1608×904, epochs 5409–5432 captured the pre-HUD scene behind the pause menu. The raw scene changed by 0.01483 mean absolute RGB per adjacent pair. The normalized depth ranged from zero to 0.02825. The largest absolute motion component was 0.469 input pixels. All 24 outputs on each path were finite with no sentinel and identical alpha between paths. The first reset frame differed by 0.000295 MAE and the other 23 averaged 0.000341. Across the sequence, 5,878 channel samples differed by more than 0.1. The small mean hides localized differences. The stock and private descriptors also differ in input-content configuration and synchronous initialization. This experiment does not isolate a cause.

At 1128×640 the 24 packets span epochs 5977–6000 in the animated loading sequence. Depth ranged from 0.0013 to 0.06758. Motion reached 225.5 input pixels. The largest disagreement occurred on the first reset frame. The loading animation gives no independent measurement of camera motion. The 1608×904 view and this sequence both require follow-up on moving geometry.

### Input controls

The GPU transfer matched the provisional sRGB decode of the saved 8-bit scene to within 0.000488 in linear RGB at 1608×904. I replayed the first eight frames with one change at a time, keeping the reset on the first frame. The table gives mean absolute SDR RGB error against the saved native scene over frames two through eight. The normal route encodes reconstructed RGB to sRGB. The encoded-input test feeds the original RGB through the same output curve. The depth test inverts samples while retaining the reversed-depth flag.

| 1608×904 control | Stock | Private |
| --- | ---: | ---: |
| Captured values | 0.00574 | 0.00560 |
| Reset every frame | 0.00744 | 0.00742 |
| Zero jitter | 0.00684 | 0.00664 |
| Negate both jitter axes | 0.00914 | 0.00907 |
| Negate motion X | 0.00588 | 0.00574 |
| Negate motion Y | 0.00576 | 0.00562 |
| Zero motion | 0.00583 | 0.00569 |
| Double motion | 0.00568 | 0.00553 |
| Invert depth only | 0.00580 | 0.00566 |
| Encoded RGB as linear | 0.25984 | 0.25986 |

The captured jitter and linear decode fit this view better than the tested alternatives. Repeated resets increased stock frame-to-frame linear RGB change from 0.000685 to 0.002116. The depth and velocity perturbations changed the output only slightly here. A lower error with doubled vectors against a temporally filtered reference does not establish a scale correction.

For independent motion tests, generate five frames of a smooth three-sinusoid field and move it right by 3 or down by 2 input pixels per frame. Use previous minus current motion. Compare the last-frame red channel against the continuous field at output pixel centers, excluding a 60-pixel border. The same test with a moving foreground rectangle uses a 9-pixel sawtooth texture, motion (−4,−2) and reversed depth 0.85 over 0.15. Compare inside the rectangle, excluding 20 input pixels at each edge.

| Stock input | Axis | Unit scale | Reversed | Zero | Double |
| --- | --- | ---: | ---: | ---: | ---: |
| 1128×640 | Horizontal | 0.01161 | 0.02489 | 0.04959 | 0.04689 |
| 1128×640 | Vertical | 0.01125 | 0.03988 | 0.05637 | 0.05705 |
| 1608×904 | Horizontal | 0.01500 | 0.06897 | 0.06212 | 0.05573 |
| 1608×904 | Vertical | 0.01566 | 0.04879 | 0.07137 | 0.07134 |

Unit scale also had the lowest error for both private translations at both sizes. For the moving object, stock unit errors were 0.0983 and 0.1071. Reversing the motion at 1128×640 yielded 0.0908 and doubling it at 1608×904 yielded 0.1039. The periodic discontinuity makes this a poor sign oracle. Use tracked nonperiodic edges and disocclusions next. Synthetic motion confirms the bridge convention on the smooth field. The game's packed velocity and sky reprojection still need independent geometric validation.

## History ownership

Two stock NGX handles used separate parameter maps on one immediate context. Stream A was a five-frame field with alternating brightness. Stream B used the complementary field. An uninterrupted A run repeated exactly on both backends. Alternating A and B changed the fifth A output. Giving B its own output texture reproduced the same differences. Resetting B on every switch also disturbed A.

| Fifth A frame vs uninterrupted A | Stock 1128 | Private 1128 | Stock 1608 | Private 1608 |
| --- | ---: | ---: | ---: | ---: |
| Alternating A/B | 0.01610 | 0.01403 | 0.01681 | 0.01495 |
| Reset B every time | 0.00413 | 0.00412 | 0.00442 | 0.00333 |

The private test used one extension and provider. The stock test used two handles. The [NGX dispatch](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/nvngx/nvngx.cpp#L80-L151) passes resources and flags to the context. The [context cache](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/d3d11/d3d11_context_impl.cpp) keys on geometry, formats, exposure mode and motion resolution. It has no stream identifier. The observed behavior is consistent with shared scaler history. Restrict the adapter to one owner per compatible context. Reject ambiguous owners and reset on a switch. Test independent contexts separately before supporting multiple views.

For an abrupt synthetic A-to-B cut, stock carried 0.00296 and 0.00411 MAE relative to a reset B frame. Private carried 0.00498 and 0.00356. Explicit reset reproduced the fresh B output exactly in all four cases. This tests reset propagation. It leaves cut detection open.

## Failure and fallback

A valid frame preceded each fault. The second input used a different native scene. The diagnostic ran one GPU compute composite into a separate RGBA8 target. It used the current native scene as the starting value, replaced only RGB when valid, preserved native alpha and blended a fixed synthetic HUD with opaque and translucent areas. The 70% diagnostic expands the 1344×756 native reference per channel with bilinear filtering before upload. This is a replay approximation. The original SDR shader, game UI and RT1/2 were outside the replay.

| Fault | FX surface after the fault | Routing result |
| --- | --- | --- |
| RGBA8 motion instead of RG16F, clear executed | All 2,073,600 pixels retained −4 in every channel. NGX returned 1 and DXMT logged invalid format 70. | Per-pixel fallback matched stock. |
| Evaluation omitted after clear | Entire surface retained −4. | Stock selected. |
| Invalid motion with no clear | Previous valid FP16 output survived byte for byte. NGX returned 1. | An unsafe validity-only route reproduced stale RGB. The explicit rejection gate selected stock. |
| Deferred clear list finished but never executed, evaluation omitted | Previous valid output survived byte for byte. | Missing execution selected stock. |

Both paths showed the same failure modes. The private path logged a rejection through its void submit interface. The [dispatch source](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/nvngx/nvngx.cpp#L146-L151) explains why NGX can report success after a void context call returns early. The invalid format test used a real evaluation. The missed-list test deliberately withheld execution. The explicit gate knew the fault from the test schedule.

On the synthetic control, all four protected cases matched an independent stock-only GPU composite byte for byte at both sizes on both backends. The unsafe stock route differed at 2,036,800 pixels at 1128×640 and 2,036,799 at 1608×904. The same test with the 1608×904 game inputs differed at 1,868,294 pixels and the 1128×640 test differed at 2,035,527 pixels. On the game replay, the protected composites matched one another, native RGB outside the HUD and native alpha everywhere. The native source remained byte-identical. Reset on the next evaluation reproduced the same reset output after each fault. This was an explicit recovery instruction. A silent rejection still needs a way to invalidate history.

The proof covers the diagnostic target. A previous frame can pass the sentinel check if the clear itself was missed. Keep the original game binding unless the current execution owns the inputs, a fresh destination and the clear. Treat a missing or duplicated list as a reason to run the original draw. Verify the claim at the actual SDR consumer with distinct frame identifiers, including a skipped clear and a skipped composite. Test partial writes and a successful return with no write before enabling replacement.

## Migration boundary

The next change should be a small stock NGX adapter confined to shadow mode. Use the existing discovery and capture code. Validate the resource descriptions, subresources, device, list ordering and epoch before dispatch. Reuse stock allocation, scaler creation, caching, synchronization and presentation. Use one compatible stream per context, reset on gaps or cuts and refuse ambiguous ownership.

If the live tests pass, temporal reconstruction can drop the private Submit.dll trampoline, custom temporal extension caller and packet ABI, private geometry whitelist, custom WineMetal host scaler, fence management and private DLL deployment for this feature. The isolated private build remains the comparison path. Independent frame generation has a separate integration boundary.

Keep the game-specific shader signatures, resource tracking, snapshots until lifetime is proven, color transfer, depth conversion, motion unpacking, sky reprojection, jitter recovery, reset policy and execution-time output selection. Keep the native TAA passes. RT0 supplies native RGB and alpha. RT1/2 feed subsequent native history. SDR t85 supplies UI and t86 supplies the scene. The 70% full-size replacement needs particular scrutiny because the game reads a smaller RT0. Prove that a rejected execution reaches the native binding exactly once. Use GPU-side validation and asynchronous diagnostics. The blocking maps in this experiment belong only in the capture and replay tools.

**Performance.** No comparable GPU timings were collected. The capture stalls for readback and the replays include upload, staging and file writes. The prior [private 70% comparison](../releases/v0.2.0-alpha.7.md) measured 39.58 vs 43.51 displayed FPS with native reconstruction retained. The next performance test should hold density, scene and runtime fixed, measure the native control, shadow and validated route, then remove one proven redundant copy at a time. Use matched display callbacks and GPU stage intervals. Retain the native passes until downstream history and fallback are understood.

**D3DMetal.** The isolated game library contained Odyssey alone. A search of the lab for DLSS feature DLLs and the Streamline interposer found no supported title fixture. The [4.0b4 bare-bottle test](2026-12-27-metalfx-architecture.md) reported both features unavailable and rejected creation of feature 1. This leaves a licensed, provisioned title and a verified in-game feature request as prerequisites for a positive control. The binary markers offer no evidence of a working presentation path. FG3 scheduling work stayed paused.

## Reproduction

The private replay directory is `temporal-20261227.3Of7CveS` under the isolated Odyssey lab. It holds the diagnostic observer, two game-free replay bottles, manifests, inputs, outputs and logs. These commands audit the retained data. To repeat the GPU runs, use a fresh copy of the replay workspace with empty result directories and the pinned runtimes. The scripts reject existing logs. Use the lab's Python with NumPy and Pillow. Keep private code, binaries, game files, screenshots and raw data in the lab.

```bash
cd temporal-20261227.3Of7CveS
python3 verify.py synthetic1128 synthetic1608 control1128 control1608 distinct1128 distinct1608 real1608 real1128
python3 audit.py synthetic1128 synthetic1608 real1608 real1128
python3 check_controls.py control1128 control1608
python3 distinct.py
python3 metrics.py real1608 real1128
python3 summary.py real1608 real1128
```

For a fresh replay, retain `data/`, the manifests, the two replay bottles and the compiled hosts in the new workspace. Run the following before the audits. Stage `separate.exe` in both replay bottles for the separate-output control. The first runner uses a shared output, the second uses separate output textures for the two streams.

```bash
python3 stage.py synthetic1128.txt synthetic1608.txt control1128.txt control1608.txt real1608.txt real1128.txt distinct1128.txt distinct1608.txt
python3 series.py synthetic1128 synthetic1608 control1128 control1608 real1608 real1128
python3 separate.py distinct1128 distinct1608
```

Each manifest row contains output name, input key, operation, reset, jitter X/Y, scale X/Y and stream index. A real manifest contains 24 original frames, nine eight-frame perturbations and five three-frame fault sequences. The synthetic and control manifests have 101 and 53 rows. The separate-output control has 30 rows. The private command uses `MS_BACKEND=metalfx` with the archived loader and a native D3D11 override. The initial builtin-only launch failed to resolve the private D3D11 DLL. The stock command uses builtin DXMT and `DXMT_ENABLE_NVEXT=1`. Verify loaded modules and the [pinned NGX ABI](2026-12-27-metalfx-architecture.md) before comparing.

For independent capture, use the same normalized formats, dimensions and parameters above. Save tightly packed planes with one row per input row and record float jitter, epoch and reset. Reject gaps and compare the entire output to the previous buffer and the cleared value. For the translation control use linear red `(sin(0.49x) + sin(0.31y) + sin(0.7(x+y)) + 3)/6`, green `0.1 + 0.7R`, blue `1 − R` and alpha one. Evaluate the field in translated coordinates at integer input indices. For the reference use `(outputIndex + 0.5) × inputExtent / outputExtent − 0.5` before translation. Check the same field with the four motion scales in the table. The first 70% capture failed at SRV creation with HRESULT 80070057 because the diagnostic removed provider initialization but still prepared the visible route. Removing that setup allowed a capture-only retry.

## Recovery checkpoint · 27 December 2026

The interrupted session left the report in the transcript and a pending roadmap edit. The repeatable observer had compiled, but the game ran the corrected single-burst build. The last capture log ended at 6000. The directory held 24 metadata files, 120 planes and one arm marker. Each packet had the expected row count, jitter, contiguous epoch and reset only at the start. The earlier capture is in `high/tiles`. The failed 70% launch left no packets in `failed70/tiles`.

The isolated game had exited. The capture clone still had the private graphics DLLs, proxy, bridge, observer and 70% INI. I moved the diagnostics, original settings from the run and capture files into `recovery-20261227/` in the same workspace. The normalized planes were hard-linked to replay inputs, so moving the capture directory before checking the bottle was necessary. The isolated path guards and four rollback hashes passed for the restored clone. The original isolated prefix also matched. The replay bottles retain their respective runtimes.

The fresh audit compared both staged input sets to the saved captures, including the resized native plane. It checked the output files and logs for 111 real, 101 synthetic, 53 control and 30 separate-output cases per size per backend. The reference repetitions, reset cuts and post-fault recovery surfaces matched byte for byte within each backend. The diagnostic gate deliberately knew which operations were missing. The next test needs to derive that decision from executed work.

See the [validation plan](../superpowers/plans/2026-12-27-stock-dxmt.md) for the next checks.

## Localized differences · 27 December 2026

At 1608×904, 2,397 output pixel instances across 24 frames differed by more than 0.1 in at least one linear RGB channel. The largest difference was red at output (171, 354), epoch 5430. Stock returned 0.17749 and private 0.66455. The corresponding input (143, 296) sits on the bright rim of a stone structure. Reversed depth stepped from 0.00177 to 0.00608 across adjacent rows. Motion there was below 0.001 pixels on both axes. The same coordinate differed by 0.433–0.487 across five consecutive frames.

For each output pixel, map its center to the containing input texel. Mark both sides of any horizontal or vertical neighbor difference above the threshold and expand by one input texel along each axis. The table compares mask coverage with the fraction of the 2,397 outliers inside it.

| Input edge | Threshold | Coverage | Outliers inside |
| --- | ---: | ---: | ---: |
| Encoded RGB, any channel | 0.10 | 31.81% | 99.12% |
| Reversed depth | 0.001 | 8.30% | 52.69% |
| Motion, either axis | 0.05 px | 2.65% | 0% |

In a 40×32 output crop starting at (150, 338), eight-frame stock/private MAE fell from 0.00730 to 0.00196 with reset every frame and 0.00164 with zero jitter. Flipping either motion axis, doubling or zeroing motion, or inverting depth each gave 0.00732–0.00738. History and sample position affect the disagreement. Zero jitter and repeated reset both worsened the full-frame comparison with native, so retain recorded jitter. The descriptor and runtime differences still prevent attributing the edge to a specific implementation choice.

A 13×13 luminance patch search over ±8 input pixels between epochs 5409 and 5432 found a median displacement of (0, 0). Of 214 textured patches sampled on a 48-pixel grid, 129 matched at zero displacement and 12 moved more than one pixel on either axis. The 95th percentile of motion magnitude stayed below 0.043 pixels in every frame. This is a stationary-camera reference with scene animation. The loading sequence had no channel differences over 0.1. Its peak was on reset at (1077, 633), with motion (225.5, 128) at the mapped input. Neither sequence provides a reliable signed pan, tracked moving foreground or gameplay cut. A new capture needs those specific cases.

## Scaler ownership · 27 December 2026

The pinned DXMT implementation stores the scaler vector on the context. NGX unpacks the handle into a descriptor and calls the context extension. The descriptor carries the reset flag but no feature identity. The lookup compares dimensions, pixel formats, exposure mode and motion resolution. A new handle with the same key can therefore find the old scaler. [NGX evaluation](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/nvngx/nvngx.cpp#L80-L151) and [context cache](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/d3d11/d3d11_context_impl.cpp#L4914-L4959).

The stock replay host created two devices and verified distinct immediate contexts. It alternated the same five A and B inputs on independent devices, one shared context, one shared context with feature destruction and recreation before every evaluation, and one shared context with reset on every handoff. Each size completed 40 evaluations. Both independent streams matched every uninterrupted FP16 reference byte. The shared run reproduced the earlier separate-output A results. Recreating each handle reproduced every shared-context output byte for both streams. A reset on every handoff matched the first fresh frames and changed subsequent accumulated frames, as expected. The earlier cut control established exact reset recovery for the same B input.

Use one owner per context and compatible key. Invalidate on a missing frame, cut, resize, device change or failed submission. A new handle alone cannot reset the history. Independent devices provide a diagnostic control. No second device is needed for Odyssey's single main view.

## SDR consumer replay · 27 December 2026

A game-free stock D3D11 host used the isolated build’s CRC-verified SDR pixel shader `1416ca7a` with a diagnostic fullscreen triangle, linear clamp sampler, unit brightness and synthetic HUD. The original captured RT0 was bound at t86 at 1344×756 or 1920×1080. The HUD was bound at t85. The diagnostic rendered the native draw first through an executed deferred command list. It rendered the candidate into a separate target using the same pixel shader. Candidate scene alpha came from the native reference, expanded per channel at 70%.

The immediate context cleared the FP16 output to −4 before evaluation. A GPU reduction flagged any nonfinite or sentinel channel across the full output. A final compute dispatch copied the alternate SDR result only if the flag was clear. The host withheld that dispatch if the clear or alternate list was omitted or submission was duplicated. The submission checks use host knowledge of the recorded operations. The pixel test runs on the GPU. Readbacks occurred after selection.

Each size completed 30 rows, including a preceding valid frame and explicit recovery reset for every condition. The invalid motion format returned 1 and logged format 70. The missing clear and stale cases retained the entire prior output. The partial test copied the previous left half into a cleared target and left the right half at −4. The duplicate test evaluated twice. The missed composite finished a list without executing it.

| Compared with native SDR | 1128×640 changed pixels | 1608×904 changed pixels |
| --- | ---: | ---: |
| Invalid motion, skipped evaluation, missed clear list, stale output, partial write, duplicate evaluation or missed alternate composite | 0 each | 0 each |
| Unsafe stale output with the clear requirement bypassed | 2,035,516 | 1,867,135 |
| Valid alternate | 1,250,034 | 1,832,475 |

All protected outputs matched all four native channels. The saved source scene and HUD were unchanged. Candidate alpha matched the uploaded native reference. Opaque HUD pixels matched even in the unsafe control. Every explicit reset reproduced the fresh FP16 and SDR references exactly.

The game’s actual deferred draw still needs an execution-time join. The existing private 70% callback redirects t86 while recording and fills the replacement later. A missed fill can therefore expose an old target. Keep the original binding and draw. For a live shadow test, record the executed resolve and SDR list generations, prove t85 and native t86 identity, and track RT1/2 through next-frame t89/t90. A silent rejection also requires a reset policy before the next accumulation. The GPU flag alone cannot inform a CPU-side NGX reset without a completion signal. The extra draw and dispatches here are diagnostic costs.

## Interrupted deployment recovery · 27 December 2026

The interrupted isolated Steam launch reached ReShade DXGI hooks. Steam recorded the game and Ubisoft launcher. The capture directory was empty. The launch and cleanup scripts depended on a different working directory and assumed the original system DLL hashes. Preview had refreshed the clone's three DLLs to the exact copies under its Wine library. The original lab still matched the backups.

I checked the isolated Steam library, game manifest, document and save routes, link isolation, executable identity and inactive runtime. I archived the proxy, observer, settings, logs, empty capture directory and refreshed DLLs. From the temporal lab root, `python3 -B analysis-20261227/live/restored.py` restored the original clone and rechecked its hashes. The recovery script is specific to the interrupted deployment.

| File | SHA-256 after restoration |
| --- | --- |
| d3d11.dll | `87870a8df5b0c9276ad6f673c8f052090b04e6157d5a201b58138173f818b5c3` |
| dxgi.dll | `492103fff66d872c34978058df1699ccf7147e0c1cbfa35dd6c2dcb6aa29a287` |
| winemetal.dll | `5e67638abcfae80af44c8c26aa6f62ea0e6824a3ffcedbc8aeeac3e4bd5c45be` |
| ACOdyssey.ini | `4b30fe26e204633727282c052bf1e1ca1e68f95868ddfe7189c94ef86fe70a72` |

The installed CrossOver Preview 27.0.0.41531 DXMT WineMetal SHA-256 was `3bdac2227cf4f4c4ac20c083abb0617af5482bfea277605df6bae9df79799409`. The old rollback hashes identify the original bottle files. The active DXMT modules must be checked separately.

## Signed gameplay motion · 27 December 2026

The 1608×904 archive supplies moving geometry missing from the stationary replay. The offline check used Python 3, NumPy 2.3.5 and the existing chain decoder. Run `python3 -B analysis-20261227/signed.py` from the temporal lab with the sibling chain archive available. Across 184 adjacent pairs, all four byte comparisons returned zero differences (RT0 against RT1, RT1 against next history, RT2 against next mask, RT0 against SDR scene). RGB changed on all 184 pairs. The mask stayed constant, so its equality alone cannot prove a fresh write.

For five pan bursts, the test decoded packed velocity into previous-frame input pixels and subtracted the change in b6 jitter. It compared bilinear predictions against mean RGB on a common interior mask with view depth between 0 and 1000 and at least 256 usable pixels per tile. The axis follows the scripted pan. The sign follows the median sampling displacement. Errors are medians of tile MAE in 8-bit levels. Projection residuals are medians of per-tile median Euclidean distances in input pixels.

| Pan | Tiles | Shift px | Unit | Flip axis | No jitter | Measured depth | Far plane | Unit wins |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| X+ | 8 | 2.74178 | 3.67483 | 9.85306 | 4.64195 | 0.01376 | 2.77286 | 7 |
| X− | 25 | −4.00930 | 2.75384 | 18.44767 | 5.39095 | 0.01609 | 9.28841 | 20 |
| Y+ | 24 | 8.05681 | 2.28876 | 27.49505 | 6.14429 | 0.03103 | 5.39695 | 24 |
| Y− | 47 | −7.18641 | 3.53785 | 26.83470 | 5.85074 | 0.01447 | 4.20918 | 47 |

Unit scale won 98 of 104 comparisons against reversed, zero, half and double motion. Double won five horizontal tiles and half won one. Unit beat a single-axis flip on 103 tiles and omission of jitter on 99. The camera reprojection used the inverse perspective matrix and the previous view projection. Measured depth reduced the median residual in every group. Keep the existing sign, input-pixel scale and jitter convention for the next shadow run. These are native tile comparisons on camera motion. Moving objects, sky, disocclusion and the live stock output need separate evidence.

## 1128×640 gameplay and captured HUD · 27 December 2026

The isolated game reached the Discovery Tour with Low AA, SDR, 70% density and 1920×1080 display. The player supplied the camera and character movement. The observer left native rendering active. The live process mapped Preview 27.0.0.41531 DXMT D3D11, DXGI and WineMetal. The game used the observer proxy. Stock NGX evaluation ran separately in the game-free host.

| Runtime file | SHA-256 |
| --- | --- |
| DXMT d3d11.dll | `265cbca903328e3ddffd5a1b7dc80427d21fbab8458c48797c9d22c427fa038c` |
| DXMT dxgi.dll | `73bcdb6f12ff3907020d2465f4874c7e09444e22772a9cee147ae3e47d60f10b` |
| DXMT nvngx.dll | `f2bc18d5bad1af68e8524fd2f3475daf39bcaf49b5ff3203c37be0947087ca8a` |
| DXMT winemetal.dll | `c23d21e6ef8331b3140b59d0b41b5cad1c9c8a7654d4715d237059e32837adc7` |
| DXMT winemetal.so | `3bdac2227cf4f4c4ac20c083abb0617af5482bfea277605df6bae9df79799409` |

The isolated commands were `python3 -B analysis-20261227/pans70.py` and, after closing the prefix-specific server, `python3 -B analysis-20261227/finish70.py`. The latter archived the deployment and verified the four rollback hashes above, NVNGX, game identity, routes and absence of game-local overrides. Each burst had 24 consecutive epochs with the cut flag set only on the first frame. The six ranges were 8081–8104, 8969–8992, 9177–9200, 9673–9696, 9945–9968 and 10377–10400.

### Native draw and history

`python3 -B analysis-20261227/join70.py` checked packet sizes, finite normalized inputs, alpha, depth range, jitter, generations and command-list submission order. All 144 epochs logged the three resolves followed by one SDR pass, with the recorded t85 HUD and t86 RT0 generations matching the submission. All 138 adjacent pairs exchanged the RT1/2 and t89/t90 generations. The initial comparison showed mismatches because the observer copied RT1/2 before the draw. Those snapshots contain the previous contents of the ping-pong targets.

`python3 -B analysis-20261227/lag70.py` verified that native RT0 at epoch N matched t89 at N+1 in all 138 pairs and the pre-draw RT1 at N+2 in all 132 triples. The pre-draw RT1/2 at N+1 matched t89/t90 at N in every pair. Both history and mask changed across each burst. The next-frame input proves the native color chain. A post-draw RT2 snapshot is still needed for a direct current-write test. The SDR output target was outside the capture.

### Motion

`python3 -B analysis-20261227/motion70.py` sampled every fifth pixel on both axes with positive reversed depth and a common interior margin. It excluded components at the packed limits of 225.5 and 128 pixels. Across all pairs, 2,071,963 pixel observations reached at least one limit before masking. Depth ranged from 0 to 0.07025424. Unit-scale motion minus the jitter change won 137 of 138 comparisons against reversal, zero, half and double scale. Half won one walking pair. Flipping the dominant axis won zero and omitting jitter won one.

The table groups pairs with a dominant median displacement above one pixel in magnitude. Errors are median pair MAE in 8-bit levels against the current raw scene.

| Axis | Pairs | Shift px | Unit | Flip axis | No jitter | Half | Double |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| X+ | 29 | 27.43750 | 3.67904 | 12.33153 | 4.49285 | 9.76050 | 12.01557 |
| X− | 32 | −31.60938 | 3.66560 | 13.68901 | 4.42761 | 9.15812 | 12.62992 |
| Y+ | 9 | 52.84375 | 4.51999 | 18.74400 | 4.94723 | 12.09438 | 13.08013 |
| Y− | 19 | −17.62500 | 3.04507 | 13.60948 | 3.91935 | 9.33130 | 11.79298 |

The walking burst's near central region (430 < x < 700, y > 275, depth > 0.025) gave median MAE 1.81630 with unit motion, 2.08946 with jitter alone and 2.22913 with reversed motion. This region includes nearby geometry. An independent moving-object track and a geometric depth check at 1128×640 remain open.

### Stock replay with the game HUD

`python3 -B analysis-20261227/hud70.py` ran 64 rows using the horizontal burst, the captured t85 and 1344×756 t86 textures and the game's SDR pixel shader. The host retained its diagnostic triangle, linear clamp sampler and unit brightness. It paired native and valid stock draws on each frame and tested the seven protected faults plus the unsafe control on frame 8992. `python3 -B analysis-20261227/verify70.py` verified exact captured input bytes and candidate alpha against the expanded native reference. All 24 stock outputs were finite and clear of the sentinel.

All seven protected outputs matched native RGBA byte for byte. The unsafe stale control changed 1,593,889 pixels. No opaque HUD pixel changed on any valid draw or fault. Of 9,561 pixels with nonzero HUD alpha on frame 8992, 1,256 were opaque. The unsafe case changed 5,774 partially transparent HUD pixels. Across the valid sequence, 142,919 partially transparent pixel observations changed with the underlying scene. All reset recoveries were byte-identical.

`python3 -B analysis-20261227/align70.py` compared the downsampled candidate RGB with previous, current and next native scenes. The current scene was closest on all 22 interior frames. Mean absolute differences were 11.59205, 1.11409 and 12.14859 levels respectively. `python3 -B analysis-20261227/reset70.py` forced a reset for every frame. `python3 -B analysis-20261227/compare70.py` verified matching first-frame FP16 and exact recovery at 8992. Over the other 23 frames, mean SDR RGB error against native was 1.25406 with accumulation and 1.09725 with reset. Reset was closer on 19 frames. Agreement with native alone cannot establish temporal stability or image quality.

Stock NGX handles the sampled geometry and retains temporal state. Keep the existing normalization and one owner per context. The next gate is a live shadow evaluation with the actual SDR target, independent post-draw history snapshots and execution-derived rejection. Keep visible routing disabled until those checks pass.

## Live shadow attempt and offline control · 27 December 2026

A diagnostic observer adds post-draw copies at deferred list close and an isolated stock evaluation at present. It keeps the original game draw. The diagnostic result starts with a copy of the SDR output. Only a validated alternate draw can replace pixels in the separate result. The observer uses one immediate context and one NGX feature. Its candidate uses the captured HUD, diagnostic sampler and unit brightness. It samples scene alpha at the nearest source pixel. This experiment does not establish equivalence to the game's sampler, constants or final display.

The first isolated run stalled in Ubisoft Connect. The retry loaded the observer and reached the warning screen, where it remained for over a minute. The game process was alive. A one-second sample showed both DXMT worker threads waiting. The log contained no SDR submission, capture arm or NGX evaluation. The startup cause remains unresolved. The successful earlier launch shared several launcher warnings, so those warnings alone cannot identify the cause. Both runs ended with prefix-specific shutdown, archived logs, empty capture directories and verified stock rollback.

The commands were `python3 -B analysis-20261227/start-test70.py` and `python3 -B analysis-20261227/start-test70retry.py`, followed by the corresponding `finish-test70.py` and `finish-test70retry.py` scripts after shutdown. The observer SHA-256 was `678d17b3faefc9da908c67d79fd51843caa0d11e31063be5dcf34122de284496`.

To isolate the GPU code from startup, a game-free host compiled the same diagnostic routine and supplied captured epochs 8969–8980. It initialized the native target from the earlier SDR replay. Run `python3 -B analysis-20261227/off-run.py offline70 offline.exe` once in a fresh output directory and verify with `python3 -B analysis-20261227/off-verify.py offline70`. The host SHA-256 was `6835cf045ea1ab0d6ac7e7090dab39b3be8df09d4a28192e55beb47adf63ab21`. It used the same Preview 27.0.0.41531 DXMT runtime.

All six valid results were finite, changed 1,571,171–1,862,553 pixels against the native reference and preserved every opaque HUD pixel. The first FP16 result matched the earlier reset reference exactly. Invalid motion, skipped evaluation, half-written output, missed clear with stale output, missing alternate draw and a second skip all preserved the complete native RGBA. The half-written result had 4,147,200 sentinel channels. The missed clear retained the previous FP16 surface byte for byte. The host withheld selection on known missed lists. The test did not exercise the observer callbacks or actual game output target.

## Stock startup comparison · 27 December 2026

The isolated stock game reached the **main menu** on one of two launches. Both used the same M4, macOS 27.2.1, Preview 27.0.0.41531, DXMT, Steam build 17083392 of Odyssey, Low AA, SDR, 70% density and 1920×1080 output. The stock controls used the original game binaries with no local D3D11 proxy or add-on. Steam ran with `-offline -silent`. Ubisoft Connect reported its offline settings as false in all five launches.

| Run | Startup evidence | Last confirmed stage |
| --- | --- | --- |
| Gameplay reference | Steam tracked a second Odyssey process 41 seconds after the first. ReShade loaded the capture observer. | Discovery Tour and six bursts |
| First diagnostic | The initial Odyssey process loaded the proxy and launched Ubisoft Connect. The log stopped at delayed DXGI hooks. | Launcher handoff before add-on load |
| Diagnostic retry | Steam tracked a second Odyssey process after 37 seconds. The add-on loaded and the swapchain resized. | Warning screen before capture |
| Stock, immediate request | Steam tracked the initial game and launcher at 18:38:18 and 18:38:20. Ubisoft Connect displayed “Preparing to launch your game”. | Steam removed the game at 18:40:01, 103 seconds after the first process |
| Stock, delayed request | Steam reported startup complete at 18:41:12. The request followed at 18:41:23. Steam tracked Odyssey at 18:41:24 and again at 18:42:20. | Main menu after the warnings and content check |

For the first stock control, pass `-applaunch 812140` with the initial Steam command. For the second, wait for a new `System startup time:` entry in the isolated Steam console log, wait ten seconds, then issue the same launch request through the running client. The second run also enabled Wine process and PID tracing. Both controls had a 240-second limit. I stopped the first after Steam removed the game and the second at the menu. The delayed run briefly showed an overlay prompt and advanced to achievement synchronization without a successful automated click. The overlay remained disabled.

The first stock control reproduced the early handoff failure with the observer absent. The initial executable load alone is insufficient evidence of game startup. The delayed run mapped Preview DXMT D3D11, DXGI and WineMetal in the later game process. Their hashes matched the runtime table above. A two-second sample showed both DXMT workers waiting shortly before the game opened its 1920×1080 window. The same wait pattern in the diagnostic retry cannot establish a deadlock. The successful gameplay run and retry also shared 19 D3D10 hook errors and byte-identical active module lists. Their observer binaries differed.

The launch timing, extra tracing and launcher state all varied. One menu arrival leaves the cause and repeatability open. Both stock controls ended with empty capture directories. The isolated server stopped and the three stock DLLs and INI matched the saved hashes and both prelaunch copies. The game executable, NVNGX, storage routes and absence of local overrides passed the isolation checks.

For the next session, repeat the delayed stock launch with the same tracing and verify entry into Discovery Tour. If that works consistently, add the proxy alone, then the known capture observer, then the diagnostic observer. Record the second game process and the last visible stage each time. Use the existing list-close and present callbacks to check the actual SDR target and post-draw history before enabling same-process evaluation. Keep the native draw active. The live fallback, HUD, synchronization, reset and timing checks remain open.

## Delayed launch and observer controls · 27 December 2026

Two consecutive stock launches reached Discovery Tour in Attika. The proxy alone and the known capture observer also reached the same scene. The observer recorded 24 consecutive frames at 70% density. This establishes a repeatable route to gameplay under the tested conditions. The live MetalFX shadow still needs a separate test.

All six runs used the isolated M4 with 16 GB, Preview 27.0.0.41531, stock DXMT, Steam build 17083392, 1920×1080 SDR, Low AA and the same Wine process and PID tracing. Each run waited for a new Steam startup marker and another ten seconds before submitting the launch request. The bound was 240 seconds from request. Times below are rounded from the request to Steam's later Odyssey process or the first captured world view. Screenshots sample the scene at intervals, so the first world time is an upper bound on arrival.

| Configuration | Later Odyssey process | First world capture | Last verified stage |
| --- | ---: | ---: | --- |
| Stock 1 | 49 s | — | Discovery Tour loading at timeout |
| Stock 2 | 65 s | 223 s | Attika, moving pedestrians and Tour HUD |
| Stock 3 | 48 s | 216 s | Attika, moving pedestrians and Tour HUD |
| Proxy only | 39 s | 201 s | Attika with ReShade loaded |
| Known observer 1 | 121 s | — | Discovery Tour loading at timeout |
| Known observer 2 | 45 s | 194 s | Attika and 24 consecutive captures |

The first observer launch waited at the Ubisoft Connect overlay prompt. After focusing that window and selecting the disabled overlay option, the launcher advanced to achievement synchronization. The second launch used the same observer and selected the same option as soon as the prompt appeared. The later game process arrived about 76 seconds earlier. The overlay remained disabled. The prompt also cleared without input in stock controls. Launcher state and network timing varied, so the comparison does not isolate a cause.

The later game processes mapped the pinned D3D11, DXGI and WineMetal modules. The proxy runs loaded the local D3D11 proxy and stock D3D11. Both observer runs mapped the same add-on and logged the SDR composite binding the resolve at t86. The proxy reached gameplay despite the D3D10 hook errors. Both DXMT workers waited during splash samples and showed activity during subsequent loading samples. All six runs passed prefix shutdown, stock DLL and INI hash checks and storage-route verification.

The final run captured epochs 6433–6456. Each had finite 1128×640 color, motion and depth, the four expected shader submissions, t85 HUD and t86 scene bindings, and 1344×756 native resolve and history. All 23 adjacent pairs matched the earlier native resolve to the next history byte for byte. RT1 and RT2 still contained the previous contents of the destination surfaces. The swapchain resize reported format 28. The SDR draw target requires its own format and identity check.

Next, use the same launch procedure with a capture-only diagnostic. Keep the native draw active and copy SDR and RT1/2 at list close. Require same-epoch submission on the presenting context and compare written RT1/2 with next-frame t89/t90. Only then enable separate NGX shadow evaluation and test fault recovery. The startup timings give no frame-rate or input-latency result.
