# Which texture reaches Present? · December 29, 2026

**A matching back buffer can fail the old device check.** A game-free D3D11 control reproduced the failure on stock DXMT with ReShade 6.8. The texture returned by DXGI was the exact render target. Its device appeared through a proxy while the immediate context exposed the native device. Comparing the two devices directly rejected the buffer before the code checked any pixels.

This explains a failure mode in the [December 28 trial](2026-12-28-live-metalfx.md). The [live follow-up](#live-follow-up--december-29) reproduced that rejection in Odyssey. The initial follow-up launch reached the menu and entered Discovery Tour loading. The 300-second launch budget expired before a gameplay burst could be armed. The observer loaded, the restoration audit passed and the run produced **zero new gameplay packets**. No replacement was enabled. There is no visible MetalFX or performance result from this test.

## Why the old log was ambiguous

The original code requested buffer zero as a D3D11 texture. It discarded the pointer if the device differed from the capture device or the descriptor failed. It then tested the surviving pointer against the SDR target. All 12 entries had `same=0 equal=0 write=0`. The middle zero meant the comparison was skipped. The archive cannot distinguish retrieval failure, descriptor rejection, device rejection or an intermediate target.

[ReShade’s resource hook](https://github.com/crosire/reshade/blob/v6.8.0/source/d3d11/d3d11_resource.cpp#L11-L26) can substitute a device proxy on GetDevice. The [device constructor](https://github.com/crosire/reshade/blob/v6.8.0/source/d3d11/d3d11_device.cpp) associates the proxy with the underlying device. Video support is an exception to substitution. The recorded Odyssey D3D11 device creation flags were zero. This makes substitution plausible. It does not reveal the missing per-frame values.

## Controlled reproduction

A small windowed host on Apple M4 used CrossOver Preview 27.0.0.41531, stock DXMT, the same ReShade proxy and a three-buffer flip-discard chain. It created a second render texture through the proxy. The game-free observer used the same DXGI probe, writer journal and row comparison as the new diagnostic. A first clear identified the synthetic SDR source. The host supplied the frame and context setup in place of game-specific pass recognition. After a warm-up present the host exercised the following cases.

| Recorded operations | Same texture | Same RGBA bytes | Last observed buffer writer |
| --- | --- | --- | --- |
| Clear the back buffer red | Yes | Yes | Clear |
| Clear a separate texture red and copy it to the buffer | No | Yes | Copy |
| Repeat the copy and clear the buffer blue | No | No | Clear |
| Clear the buffer red, snapshot it, then clear it blue | Yes | No | Second clear |
| Record a clear and copy on a deferred context, then execute | No | Yes | Executed copy |

All five GetBuffer calls succeeded. The descriptors matched 1920 × 1080 RGBA8 UNORM, one sample, one mip and one slice. The returned resource’s device and the native context’s device differed by both raw pointer and canonical IUnknown. **Switching that comparison to IUnknown alone would still fail.** The native swapchain device matched the context device. The back buffer, SDR source and known same-device reference agreed when all three devices were obtained through the texture API. Both device views reported the same nonzero ReShade association tag. The tag is diagnostic only.

The old gate rejected all five. The diagnostic issued zero replacement writes. An independent check compared all 8,294,400 bytes per final image with the expected solid color and checked the ordered writers. Releasing the resources permitted ResizeBuffers to 1280 × 720. The controls isolate resource identity and ordering. They do not measure reconstruction, HUD quality or display timing.

## Follow the resource through presentation

1. **Game draw.** The previous trace linked the native scene to pixel-shader slot 86 and HUD to slot 85. The SDR draw targeted a 1080p texture. Its capture occurred at deferred list close, so later commands in the same list also matter.
2. **Submission.** The new journal records full-size tracked render-target draws, their shader and large bound inputs, clears, resource copies, region copies and resolves. It joins deferred lists at execution. It rejects stale, mixed-context and overflowed evidence. A binding indicates a possible input. The journal cannot exclude untracked UAV, update or external writes.
3. **DXGI.** Read buffer zero afresh. Log HRESULT, descriptor fields, raw and COM texture identity, device comparisons, context, ordering and epoch separately. A verified device permits a diagnostic read of a distinct buffer. Read permission confers no write permission. Compare each row with the saved SDR image and record whether a comparison ran.
4. **Later work.** [ReShade invokes the add-on](https://github.com/crosire/reshade/blob/v6.8.0/source/dxgi/dxgi_swapchain.cpp) before its effect runtime. In the reviewed [DXMT swapchain](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/d3d11/d3d11_swapchain.cpp), presentation can use the buffer or a spatially scaled derivative. The [Metal presenter](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/dxmt/dxmt_presenter.cpp) binds its selected source and a gamma lookup table, then draws a fullscreen triangle into a separate drawable with optional gamma correction. This is a source model. The installed binary’s exact branch is unverified. A D3D11 readback cannot establish display delivery.

## Routing decision

Keep stock DXMT. For each isolated burst require one swapchain, unchanged geometry, a complete same-context command history and 12 paired SDR and final images. Recheck both native history joins, all alpha bytes and opaque HUD coverage. Inspect partial transparency, actual sampling and brightness separately.

| Evidence | Next experiment |
| --- | --- |
| SDR target is the final texture, the composite is its last writer and the bytes match | Test a scene input selection at the original SDR consumer. Keep the native scene as the default and preserve the original HUD and output state. |
| A later copy or conversion consumes SDR | Prove its input, subresources, format, ordering and any other readers. Retain the operation and test upstream selection only if the other consumers remain correct. |
| A later draw composites more content | Preserve that draw. Identify its scene input and test there if the earlier input is shared. |
| Missing writer, mismatched image, changed device or ambiguous history | Keep native. Extend coverage at the unexplained operation. |

The first candidate avoids an extra full-frame write at Present and an independent HUD redraw. It requires a verified producer before playback, current-frame GPU validation, safe fallback and state restoration. A late successful evaluation cannot retroactively replace an earlier draw. Keep the native history producer through skipped, invalid, stale and camera-cut recovery tests. Reject stale generations on resize and release references before resize. Do not remove the native reconstruction until every history consumer has an owner.

## Backend and cost comparison

| Route | What the evidence supports | Engineering decision |
| --- | --- | --- |
| Stock DXMT D3D11 | [NGX](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/nvngx/nvngx.cpp) forwards supersampling to the supplied context. The [context](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/d3d11/d3d11_context_impl.cpp) caches compatible scalers and queues work after invalidating the current pass. Invalid textures or motion can return early despite NGX success. | Keep one history owner per compatible stream, reset on discontinuities and verify fresh output. Prefer render-resolution float motion to avoid the display-resolution motion reduction pass. No stock NGX FG path was demonstrated. |
| Native MetalFX | [Apple’s toolkit](https://developer.apple.com/games/game-porting-toolkit/) and [temporal sample](https://developer.apple.com/documentation/metalfx/applying-temporal-antialiasing-and-upscaling-using-metalfx) assume access to engine inputs. The local MetalFX SDK header specifies texture usage requirements, private output storage and an optional fence for untracked resources. | Retain normalized color, matching jitter, current-to-previous motion in render pixels and reversed depth. Reuse resources by descriptor and in-flight lifetime. Keep producer, validation and consumer ordered on the GPU. Use blocking readbacks only for diagnostics. |
| D3DMetal 4 NGX to MetalFX | [CrossOver documents title support](https://support.codeweavers.com/advanced-settings-in-crossover-mac-26?kb_language=en_US). The [installed 4.0b4 probes](2026-12-27-metalfx-architecture.md) reported both features unavailable to bare callers. | Require an isolated supported D3D11 title with known-good DLSS, verified module selection and changing output under matched on/off input. Confirm MetalFX execution independently. D3D12 success would only validate D3D12. No Odyssey migration. |
| Postframe 2.2 | The [developer listing](https://apps.apple.com/ro/app/postframe-frame-generation/id6838287813?mt=12) describes external capture, prediction, Motion Search and a NotProton plugin. It does not document the plugin’s hook site, texture ownership or access to engine motion and depth. | Compare request lead, pacing, GPU cost and added delay. Treat direct render hooks and zero-copy delivery as unverified. Keep the native presentation owner. |

The largest obvious diagnostic costs are staging reads, per-frame scratch allocation, extra full-frame conversion and duplicate compositing. Pool scratch resources first. Then test GPU selection without CPU mapping against the fault corpus. Remove a conversion only after matching the original sampler, color transfer and alpha. Measure each change separately. The [FG1 phase analysis](../testing/fg1-single-owner.md) remains independent.

## Live follow-up · December 29

A subsequent isolated Discovery Tour run verified the D3D11 boundary. All 12 consecutive frames returned buffer zero successfully. The SDR target matched by raw pointer and canonical COM identity. The descriptor, native swapchain and context device, and like-for-like texture owners agreed. The device obtained from the texture differed from the native context device by raw pointer and IUnknown, with the same nonzero proxy association tag. This reproduced the old rejection on all 12 frames.

All 12 distinct native images matched the SDR list-close snapshots byte for byte across 99,532,800 bytes. The thirteenth probe was a stop check without a captured image. All 12 shadow evaluations passed, both native history surfaces matched across 11 transitions, and alpha and 1,256 fully opaque HUD pixels per frame were preserved. No replacement writes occurred. Stock restoration passed.

Every destination journal showed a clear, the four-vertex SDR composite and four later six-vertex draws sharing another pixel shader. No intervening copy or resolve was observed on that target. The last of those draws is the last observed writer candidate. Playback callbacks precede execution, and the snapshots cannot isolate individual draw contributions. Check those draws and effective bindings before testing scene selection at the original SDR consumer. Keep downstream draws intact. Visible replacement and display delivery remain unverified.

## Which draw changed the image?

A later isolated Discovery Tour capture on M4 ran the same 70% density, Low AA, SDR, Preview 27.0.0.41531, stock DXMT and ReShade 6.8 configuration. The observer sampled the effective D3D11 state and captured the target immediately before each of five draws. Each recording had a separate snapshot slot. The playback journal supplied the order. The independent list-close and pre-effects DXGI samples supplied the endpoints.

| Stage | Observed in all 12 frames |
| --- | --- |
| Deferred SDR consumer | Reads the native 1344×756 resolve at t86 and 1080p HUD at t85. Changes all 2,073,600 RGB pixels relative to the cleared target. |
| First immediate draw | Its input matches the SDR list-close snapshot exactly. |
| Four immediate six-vertex draws | Same 1080p RTV, a different t85 and no t86. Zero RGBA differences across each of the 48 intervals through buffer zero. |

The SDR composite was the last observed operation to change pixels in this sample. An identical write is indistinguishable from no coverage. Preserve all four later draws. The target had one mip, one slice and only the render-target bind flag, excluding a UAV view of that allocation. No later copy, resolve or clear appeared in the destination journal. This does not exclude other paths or prove drawable delivery.

The [interval analyzer](../../tools/temporal/contribution.py) rejects missing or repeated recording slots and mismatched endpoints. Run its synthetic controls with Python and NumPy using `python3 -m unittest discover -s tools/temporal`. Validate the effective views, resource generation, context types and playback journal before using the analyzer. The readbacks are confined to bounded diagnostics.

## Testing the original scene consumer

The [pinned NGX implementation](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/nvngx/nvngx.cpp#L85-L148) returns success after a void [temporal call](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/d3d11/d3d11_context_impl.cpp#L5232-L5369) that can return early. [Immediate playback](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/d3d11/d3d11_context_imm.cpp#L523-L578) queues encoding. [Deferred playback](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/d3d11/d3d11_context_def.cpp#L397-L429) is unimplemented on that revision. The installed binaries were checked by hash and tested directly. Source equivalence to the pin remains unproven.

A game-free consumer test used a deferred producer stamp, an immediate sentinel clear and temporal evaluation, a full-output GPU validation pass and an immutable expected generation on the deferred SDR consumer. The shader keeps native filtered alpha and selects reconstructed RGB only on a matching nonzero stamp, no invalid pixels and all 16,200 validation groups. It uses the original HUD sample and brightness calculation. The list clears the ticket after the draw.

All 12 stock shader replays matched the saved references. Seven final frames selected different RGB. Five fault cases returned exact current native RGBA. These covered an older consumer list, skipped evaluation, withheld producer list, invalid motion format and second playback of the same list. First playback used reconstruction before the second returned native. The withheld producer case had 16,200 valid groups but no stamp. Invalid motion returned API success with an invalid output. Alpha and opaque HUD differences were zero. The first fixture also tested a missing clear with validation withheld. Both fixtures use controlled faults and resets. It cannot certify unobserved backend failures or sustained history continuity.

## Visible consumer trial in Attika

**MetalFX reached the game window in a bounded 12-frame trial.** The private observer used the original four-vertex SDR draw with a guarded pixel shader variant. The shader retained the filtered native scene alpha, HUD, sampler and brightness calculation and selected reconstructed RGB on a valid ticket. The observer restored the pixel shader and extra bindings and left native history and all downstream draws in place. Present performed no replacement writes.

The resolve list recorded the stamp. The immediate context normalized inputs and evaluated before playback of the separate SDR list. Render-resolution motion was used. The observer checked the native swapchain, like-for-like device owners, proxy association, context, effective target, shader and scene bindings. It restricted the test to one stable 1920×1080 SDR stream. The post-draw checks compared an independent stock shader replay, the SDR list-close snapshot and DXGI buffer zero.

- Nine frames changed between 1,711,381 and 1,792,199 pixels versus the stock reference. All three native controls matched every byte, including skipped evaluation and invalid motion despite NGX success. Each recovery requested a reset.
- All 12 DXGI images matched the SDR output. Every alpha byte and all 1,256 opaque HUD pixels per frame matched the reference. Both native history planes matched at all 11 adjacent joins.
- Two 1920×1080 window captures matched 99.90% of the reconstructed RGB channel values below the top 80 rows, excluding a ReShade banner. The corresponding stock references matched 34.62% and 39.72%. A subsequent fallback window capture matched 99.90% of stock channel values in the same region.

The run used blocking post-draw evidence collection and a separate offscreen stock replay. It provides no performance or latency result. A stationary camera and moving pedestrians do not establish camera-cut behavior, transparent content quality, sustained stability or correctness across resize. The experimental add-on was removed and the isolated installation passed the stock and route audit.

## Sustained stationary trial and recovered GPU trace

A subsequent fixed-size lab build dropped the full-frame diagnostic copies of the HUD, native scene, history and back buffer. It retained the three low-resolution input snapshots, input normalization, sentinel clear, complete GPU validation and one guarded composite. A ring of 16 small staging buffers reports producer validation at least two epochs later with DO_NOT_WAIT. The GPU decides selection for the current draw. The delayed CPU report cannot certify consumption or immediately repair scaler history after an unexpected rejection.

The first run stopped after 13 declined SDR recordings. A forced interleaving reproduced the lost recording when a worker failed to acquire a mutex while holding the resource catalog. The [isolated locking example](../../tools/temporal/recording.hpp) releases the catalog before waiting for the recording mutex. After contention, look up the list again, check the epoch and shader and resolve fresh bindings. The CPU may wait for another recording thread. There is no GPU wait in that handoff.

In the next Attika run, 61 periodic samples across approximately 140 seconds showed 299 recovered SDR and 131 recovered temporal lock conflicts. The final periodic sample recorded **7,104 produced, 7,101 accepted, three pending**, zero rejects, zero skips, one initial reset and no crossed epoch. The bounded stop followed. These are observer counters. The mouse trial left the camera stationary. The interrupted driver required separate isolated shutdown and restoration, which passed the stock audit.

The interrupted Metal System Trace was recovered by importing a copy of the raw Apple trace with the same template. Neither 70% run exported any displayed-surface intervals. All presentation handlers reported status 3. **No displayed FPS or latency result is available.** The observer revisions differed by the recording fix. These are separate short runs in the same scene on the same 60 Hz configuration, with uncontrolled NPC activity and long request stalls.

| 70% run | Trimmed request intervals | Request spacing P50 / P95 / P99 (ms) | GPU active per request, mean (ms) |
| --- | ---: | --- | ---: |
| Native reconstruction | 399 | 17.097 / 22.138 / 116.010 | 15.621 |
| Guarded MetalFX | 322 | 20.181 / 24.710 / 55.788 | 18.341 |

Mean GPU activity increased by 2.720 ms per request in these samples. This comparison cannot isolate integration overhead or establish a benefit over 100% density.

The [scaler interval join](../../tools/temporal/scaler_intervals.py) matched all 323 distinct MetalFX parent frames after trimming five requests from each end. The previous timing check rejected 263 overlapping wait boundaries and one split middle encoder. Require ordered parent encoder IDs, unique child work and disjoint processing intervals. Exclude wait encoders and gaps between split segments. The sum of pre, middle and post processing was **2.155 / 2.403 / 2.647 ms** at P50 / P95 / P99. This is GPU activity within the scaler. It does not measure end-to-end impact.

Run the portable controls from the repository root with Python, NumPy and a C++20 compiler.

```sh
python3 -m unittest discover -s tools/temporal
c++ -std=c++20 -pthread tools/temporal/test_recording.cpp -o /tmp/metalscaler-recording-test
/tmp/metalscaler-recording-test
```

## Moving camera and diagnostic recovery

A separate 24-frame Attika run captured movement across the plaza. This build collected blocking evidence after playback. It is suitable for checking image contents only.

- Across 23 adjacent raw image pairs, [unit pixel motion minus the jitter change](../../tools/temporal/reprojection.py) had lower mean absolute error on every pair than reverse, zero, half or double motion, omitted jitter or opposite jitter. Median error was 3.544 versus 15.309 for zero motion on shared interior support, using the arithmetic mean of the three 8-bit color channels. Median per-pair displacement over positive depth was 78.30 input pixels. Readback delays exaggerate displacement per frame.
- The original SDR draw selected reconstructed RGB on 22 frames. A skipped evaluation and an invalid motion format that returned NGX success each matched the native reference byte for byte. The two recoveries requested resets. Initial and separately forced resets also selected fresh output. No automatic camera-cut detection was tested.
- All 24 final DXGI images matched the SDR output. Every alpha byte and 30,167 opaque HUD samples matched native. Both native history planes matched at all 23 joins. For 183,399 partially transparent HUD samples on accepted frames, an independent calculation using the clipped linear output, sRGB transfer and premultiplied HUD agreed to within one 8-bit step per RGB channel. This checks the blend at unit brightness. It cannot assess translucent geometry inside the scene.
- Four 3840 × 2160 window captures were box-filtered to 1920 × 1080. Below the banner, three were closer to the reconstructed image than stock (mean absolute channel errors 0.70, 0.82 and 0.51 versus 1.46, 1.43 and 1.46). The fourth aligned with the invalid-motion fallback. The window samples do not measure display cadence.

## Keeping invalid history off screen

An asynchronous receipt can arrive after more evaluations have been queued. Without another check, a fresh output could still depend on a rejected predecessor. The [GPU validator](../../tools/temporal/continuity.hlsl) now checks the prior stamp, group count and error before accepting continued history. Preserve the three words in a reusable GPU buffer before the consumer retires its ticket. A failed predecessor sets bit 1. Bit 0 still denotes invalid output pixels. The consumer requires a current stamp, 16,200 completed groups and zero errors. Only the validation entry point paired with an actual scaler reset ignores the prior receipt.

The [CPU tracker](../../tools/temporal/feedback.hpp) requests recovery when an asynchronous error reaches the CPU. A late failure from before the latest reset still counts, but cannot invalidate recovered history again. The fixed-size lab integration adds a 12-byte GPU copy per production and keeps the existing nonblocking staging ring. It adds no full-resolution copies or CPU waits.

The game-free DXMT fixture withheld evaluation, withheld resolve-list playback and supplied an invalid motion format. After **each** fault, a successful evaluation without reset completed every group and was still routed to native. A reset restored selection. Old-list and repeated-consumer controls also matched native. The built-in compiler rejected the first version's `isfinite` expression. Both entry points compiled with an IEEE exponent check, and the fault fixture ran with that version.

```sh
c++ -std=c++20 tools/temporal/test_feedback.cpp -o /tmp/metalscaler-feedback-test
/tmp/metalscaler-feedback-test
```

A separate numeric control wrote a single binary16 component after evaluation. Tests covered red at the bottom-right output pixel and alpha at an interior pixel. NaN, both infinities and the −4 sentinel each forced exact native fallback. The largest positive finite half and zero passed validation in both channels.

### Nonblocking recovery in Attika

With one deliberately invalid motion format at output 480, the GPU flagged the bad output and the next three dependent outputs. The first rejection reached the CPU after three more submissions. Output 484 requested a reset. The three older receipts arrived later without triggering a second recovery.

Across 62 observer samples in about 132 seconds, the run reached its cap of **7,200 produced, 7,193 accepted, four rejected and three pending**. The counters showed no skipped recordings or crossed epochs, 318 recovered SDR lock conflicts and 134 recovered temporal lock conflicts. The only resets were startup and recovery. Four samples of game-process resident memory ranged from 962 to 1,047 MiB. They do not measure total GPU memory or establish long-term memory stability.

Window samples showed different camera angles around an idle character. This run collected producer receipts, without per-frame image readbacks. The separate movement test above checks actual composition. Neither run establishes displayed FPS, latency, quality during long traversals, automatic camera cuts or resize recovery. The isolated game was stopped and stock files and routes passed the restoration audit. The test-only injection build is excluded from distribution.

## Deferred playback and swapchain retirement

A game-free DXMT fixture retained an unconsumed deferred draw across scaler and output recreation, then reused the same epoch number. Omitting the retirement clear in a negative control let the old list change 1,871,815 pixels versus native. With the production clear, replaying the old draw matched native exactly. The new draw still selected fresh output on both trials. Releasing the scaler alone cannot invalidate the resources held by an outstanding list.

A separate [ownership guard](../../tools/temporal/swapchain_owner.hpp) stops new work on the owning ReShade swapchain's destruction or reset, including resize. Under the recording guard, retire the stream, invalidate its ticket before releasing the feature and drop pending references to the backbuffer. A different swapchain cannot stop this owner. After retirement, even a reused pointer stays ineligible.

The game-free ReShade host deliberately retained two references to buffer zero until reset. It completed ten original presentations, resized the buffers to 1280 × 720, then restored 1920 × 1080. The callback retired once and the probe remained inactive for 12 presentations at each new size. This fixed-size candidate intentionally requires a new session to reactivate. The callback has yet to be verified during a real game transition. The display settings were unchanged.

```sh
c++ -std=c++20 tools/temporal/test_swapchain_owner.cpp -o /tmp/metalscaler-owner-test
/tmp/metalscaler-owner-test
```

## Camera continuity and input lifetime experiments

The private Odyssey probe already creates an NGX Super Resolution feature and evaluates it on the immediate context under stock DXMT. Its fixed stream owns the normalized inputs, reconstructed texture and feature until retirement. The candidate binds nine constant parameters once and resolves the evaluation entry point once. Only jitter X, jitter Y and reset vary per evaluation. The twelve replay composites were byte-identical with and without this change. This comparison measures output equivalence. There is no timing result for the binding change.

### When history can continue

The [CPU guard](../../tools/temporal/transition.hpp) requires ordered playback, two alternating color and mask history pairs, stable finite depth terms and the measured eight-phase jitter sequence. A broken join withholds production. The next valid pair requests a reset. All 23 archived motion joins passed with depth terms held constant because that capture omitted them. An earlier live test confirmed the initial hold and reset. The Tours menu appeared without breaking those signals.

Camera pose gives another check. Across 184 archived adjacent pairs, projecting the preceding eye position through the next frame's previous matrix produced a maximum residual norm of 0.000635 in clip coordinates. The largest position step was 0.103 world units. These samples cover ordinary motion. They do not determine universal cut thresholds.

The optional `MS_ODYSSEY_CAMERA` variant of [continuity.hlsl](../../tools/temporal/continuity.hlsl) reads the existing camera and previous projection snapshots as float4 buffers at t3 and t4. Expand the prior buffer, ticket, initialization and receipt together from 3 to 17 uints. The extra words hold the inverse view rows and two lens scales. Keep the 16,200-group check, use the same reset decision for the scaler and validator, and preserve the ticket before the draw retires it. The default variant still uses three words.

The first thread checks the current basis, lens, finite projection inputs and positive depth divisor. On continuation it also checks the previous eye, axes and projection scale, position steps below one world unit, relative rotation below about 15 degrees and lens changes below 5%. These conservative limits can reject fast motion. A cut with a small pose change and internally consistent previous matrices can still pass. The check runs after evaluation, before composition. Error bit 2 selects native output. The predecessor check blocks dependent output until a reset.

In a twelve-frame DXMT replay, synthetic translation, a mismatched previous matrix, rotation and a nonfinite camera on reset all produced exact native fallback. One dependent frame also fell back. The next scheduled resets recovered and the repeated consumer used native output. All alpha and opaque HUD comparisons passed. A second replay doubled the previous horizontal projection row, set the depth divisor to zero, halved the homogeneous row and put a NaN in the depth offset. Comparing normalized directions alone missed the row scaling. Multiplying each row by the stored inverse lens scale retained the magnitude check. The revised validator rejected all four cases, blocked the dependent frame and recovered on reset. It preserved all twelve final composites from the original test. These were controlled matrix substitutions over archived images. The live attempts stopped during startup before activation, so genuine camera cuts and automatic recovery remain open.

### Reading inputs at the draw

The [deferred normalization helper](../../tools/temporal/early_normalize.hpp) records the existing dispatch while the three validated pixel inputs are live. The caller must verify the view and resource identities, subresources, device and recording context, preserve the constant snapshots, and decline replacement on a mismatch. The same ordered producer and consumer checks still apply. The private candidate removes three texture copies and one separate normalization command list. It keeps the original SDR composition and the output sentinel.

A synthetic 1128 × 640 fixture overwrote the source textures after recording the early dispatch. Removing the color, motion and depth snapshots in sequence produced zero differing output pixels at every step. Delaying each direct read until after overwrite changed all 721,920 pixels of the corresponding output. The three copies total 8,663,040 bytes of source data per eligible frame. Actual memory traffic, the cost of restoring compute bindings and the effect on game pacing remain unmeasured.

### Display evidence

The [display audit](../../tools/temporal/delivery.py) matched 471 swaps in an archived standalone direct-presentation control. The recovered game trace had 333 requests, 333 status-3 handlers and zero displayed-surface intervals. The audit rejected it. A game measurement still needs a verified mapping from the guarded composition decision to the presented drawable in the same stream generation. No displayed FPS or speedup follows from these experiments.

Run the portable checks from the repository root with a C++20 compiler and Python with NumPy installed.

```sh
c++ -std=c++20 tools/temporal/test_transition.cpp -o /tmp/metalscaler-transition-test
/tmp/metalscaler-transition-test
python3 -m unittest discover -s tools/temporal
```

## December 30 camera recovery and display control

The camera trial reached its scheduled shutdown. The shadow path stopped earlier on
the thirteenth cumulative rejection. Four camera discontinuities and nine dependent
frames had complete matching stamps. Three intervening resets were confirmed.
An earlier launch process logged an access violation. The gameplay process continued
logging graphics calls after the shadow stop. The available logs lack a gameplay exit code.

For the optional camera variant, retire staging receipts in submission order with
nonblocking maps. Retain the 16-slot overflow stop. A complete flag 4 on a
non-reset submission starts a transition. A complete flag 2 belongs to it only
when it follows a transition rejection at the preceding epoch. Keep the cumulative
hard failure limit at 12 and stop on the thirteenth unresolved transition rejection.
Only a confirmed reset clears that run. Flag 8 identifies malformed camera data
or a broken predecessor stamp or group count. All nonzero flags still select native
output. Retain the full group count and history invalidation checks.

A deterministic replay of the archived receipt sequence reached the final reset
request without stopping. Its successful completion was simulated. A separate
12-frame DXMT matrix fixture matched all reference composites byte for byte,
including five native fallbacks. Alpha and opaque HUD comparisons passed.

The trace used the Wine process label. Match the attached PID and game module,
then join each request command ID to its unique GPU frame and the application surface
in the display label. The direct trace contained 207 requests, 206 status-2 handlers
and 205 matched display intervals. Two requests followed the final swap. The final
foreground check failed. This is a diagnostic control for the join. A valid timing
sample still requires uninterrupted window evidence and a separate GPU composition
decision per presentation.

The early normalization fixture preserved the bound compute shader and matched
the snapshot reference after releasing the input references before first playback.
A second execution of the same list read the overwritten inputs. The ordering
guard rejects duplicate producer submissions. Verify the complete path with moving
HUD content before measuring the candidate.

```sh
c++ -std=c++20 tools/temporal/test_camera_feedback.cpp -o /tmp/ms-camera-feedback
/tmp/ms-camera-feedback
python3 -m unittest discover -s tools/temporal
```

## December 30 upstream DXMT control

The [upstream NGX implementation](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/nvngx/nvngx.cpp)
uses the [D3D11 context extension](https://github.com/3Shain/dxmt/blob/f9bff574266e135291e00099de2268738b1f72ce/src/d3d11/d3d11_interfaces.hpp).
The direct control queried ContextExt1 and checked the temporal scaler feature on
the immediate context. The descriptor used 1128 × 640 inputs, reversed depth,
low-resolution motion, unit motion scales and pre-exposure, no exposure texture,
and the same jitter and reset sequence as NGX. The GPU validator checked the
output after each void call.

The unmodified [DXMT v0.81 release](https://github.com/3Shain/dxmt/releases/tag/v0.81)
passed with both NGX and direct COM in separate processes. The release archive
matched its published SHA-256. The loaded Windows DLLs matched the release files
and the host process mapped the release winemetal library. Earlier mixed-runtime
attempts were excluded because the loader replaced several modules.

All 49 captured files matched byte for byte across upstream NGX, direct COM and
the bundled DXMT NGX reference. The 12-frame fixture included five exact native
fallbacks, camera and projection faults, and repeated consumer playback. This
establishes stock compatibility for the tested fixture. It uses pre-normalized
inputs and synthetic matrix changes. The private runtime lacked an NGX export
table. No wrapper overhead or live gameplay performance was measured.

## December 30 live camera recovery

The isolated NGX snapshot build completed the eagle-view round trip in Discovery
Tour. The final drained counters were 2,991 submissions, 2,954 accepted receipts,
37 rejections, one skip and 11 resets. Ten camera mismatches invalidated 27
dependent frames. Each sequence ended with a confirmed reset. Hard failures and
crossed epochs stayed at zero. The operator reported a clean image during movement.
Screenshots showed the changing HUD. The run captured no per-pixel fallback or
alpha comparisons and no per-presentation GPU consumer choices.

After disarming, three foreground samples and both module maps agreed. The direct
display trace had 126 requests, 125 handlers and 123 intervals. All intervals
matched unique GPU frame and application surface pairs. One extra interior request,
one status-3 handler and inconsistent callback coverage at adjacent intervals
prevent full-stream acceptance. Two requests followed the final swap. The diagnostic
helper isolated three sections of 2, 57 and 61 strict matches. Retain the failed
whole-trace result. These sections establish a local unarmed display control only.
The planned stop and stock audit succeeded.

## December 31 · From the consumer to a drawable

**Gameplay delivery remains unverified.** The bounded diagnostic connected all
67 traced requests in a windowed control to a consumer decision, Metal command,
GPU submission, IOSurface and successful drawable callback. The OS composited the
window. The one Odyssey launch ended during startup before arming. Neither run
establishes direct gameplay delivery or performance.

### What the archived trace explains

All 126 native05 requests had one matching IOSurface write and GPU submission.
Only 97 had a matching application command submission row. The Metal object
table had 126 command labels, all generic. None identified a consumer.
Request 2 targeted frame 6 on surface 45. The next displayed frame was 7 on
surface 215. Two handlers arrived 4,333 ns apart with statuses 3 and 2. There
is no independent drawable key for that earlier run. The second handler in
interval 60 preceded interval 61 by 845,125 ns. Keep both in 60. Requests 124
and 125 followed the last swap. The 120 local control matches remain unchanged.
The entire trace still fails.

### Reproduce the offline checks

Use a Python environment with NumPy. From the research checkout run

```sh
python3 -B -m unittest discover -s tools/temporal -v
git diff --check 8177526 HEAD
```

The [consumer patch](../../tools/temporal/odyssey-consumer.patch) targets the
public hook at `b8d66beb2becbae445b594935bbcdf292e64c0d7`. In a disposable
checkout of that revision, use `git apply --check` and `git apply` with the
absolute path to the patch. Follow that revision's `docs/community.md` for the
hook build. A fresh application reproduced the same hook sources and compiled.
Record the binary hash separately for each build. This diagnostic is expensive.

1. The actual consumer pixel shader writes a second RGBA8 target. RGB packs
   the 24-bit epoch, low byte first. Alpha encodes native (1) or reconstructed
   (2). The observer reads the center pixel and copies the GPU ticket before
   invalidation. It never uses producer counts to select the source.
2. An eight-slot nonblocking ring retains ordered evidence. One stream lifetime
   starts with its first recorded epoch as generation. Resize or destruction
   retires it. The observer limits pixel controls to the first 720 epochs and
   saves up to 12 sets on initial sampling and source changes. The four packed
   1920 × 1080 RGBA8 files in order are the immediate composite, pre-effect
   back buffer, original shader control and HUD. Use `verify_pixels` on matched
   sets. Require opaque UI coverage, exact alpha, identical native fallback
   and no unexplained later change. Inspect partial transparency separately.
   A center stamp cannot prove full-frame pixel correctness.
3. At Present the hook attaches four uint64 values to the native swapchain
   using the GUID in `proof.inc`. The values are generation, epoch, next DXGI
   serial and resource identity. The private lab observer checks the serial
   and back buffer against the actual non-spatial Present, carries them through
   deferred encoding and labels that exact command buffer twice. First it
   records `MS31-G-E-S-R`, then `MS31-G-E-D` with drawable ID D. Both labels
   must have the same object ID and GPU frame. Capture actual command completion
   and the displayed time from the drawable's presented handler.
4. The private observer and runtime are excluded from this branch. Stock DXMT
   alone does not emit these diagnostic records. For an independent observer,
   use these whitespace-delimited records with decimal identifiers, host seconds
   for time and a separate log for consumer rows. Keep traces and logs private.

```text
MS31 consumer G E S R stamp choice ticketEpoch flags groups
MS31 request pid G E S R D
MS31 complete pid G E D commandBufferStatus
MS31 shown pid G E D presentedTime
```

### Acceptance procedure

Keep the original foreground, module hash, single PID, swapchain, display and
geometry checks. Export each table from the same Metal System Trace run to
`<schema>.xml`. Keep rejected captures intact.

| Evidence | Schemas |
| --- | --- |
| Requests, callbacks and displays | ca-client-present-request, ca-client-presented-handler, displayed-surfaces-interval |
| Command and frame | metal-gpu-intervals, metal-object-label, metal-application-command-buffer-submissions |
| GPU write | metal-io-surface-access, metal-gpu-submission-to-command-buffer-id |

Use the PID-filtered input tuples defined by `display_trace.direct_intervals`.
Read direct display frame and application surface from the displayed label.
Reject mixed or composited displays, missing samples, and unsupported paths.
The following fragment runs with those checked inputs from `tools/temporal`.

```python
from command_trace import records, command_tables, link
from attribution import attribute

log = records(lines, pid)
tables = command_tables(directory, pid, requests)
consumers, presents, writes = link(log, pid=pid, requests=requests,
                                   frames=frames, **tables)
result = attribute(pid=pid, generation=generation, requests=requests,
                   frames=frames, displays=displays, handlers=handlers,
                   consumers=consumers, presents=presents, writes=writes)
```

The full gate additionally requires equal stream lengths, unique writes,
continuous epochs and serials, stable resource identity, completion status 4,
handler status 2 and the existing callback clock checks. Run `anomalies` for
diagnosis only. Never shift a handler into another interval or discard a
failed boundary to obtain a pass.

### Results and next step

The isolated ARM64EC diagnostic build retained the pinned NGX DLL. All 49
files in the 12-frame replay matched the bundled reference. A separate
180-present window test exercised native, reconstructed and camera-rejected
tickets. The 67 requests within its trace comprised 45 native and 22
reconstructed decisions. Both command labels, encoder and submission IDs,
surface, callback ID and positive time matched throughout. The test uses
synthetic inputs. It does not measure live image quality.

Camera06 reached swapchain creation and resize. The isolated Windows Steam
client had already exited with code 1. The tracked game produced a dump with
zero exception code and address. The earlier access violation was in another
process. The same D3D11CoreCreateDevice warning appeared in successful Camera05.
Causation is unresolved. The probe remained disarmed, zero packets were
captured, and stock restoration and all 60 pins passed.

Next isolate client startup and module routing with the observer disarmed.
Capture exit status and module identity separately for client and game before
another authorized gameplay run. Keep timing comparisons closed until full
direct delivery and live transition pixel controls both pass.

### Camera07: startup progressed, live attribution rejected (December 31)

A fresh isolated runtime retained the diagnostic DXMT modules and restored
the separate Wine fallback routing rather than duplicating the modules in both
loader paths. The original NGX provider and add-on hashes were retained.
The split-runtime game-free controls remained consistent (49/49 replay
files, 180/180 synthetic choices and callbacks, 67/67 window-command links).
These are offline controls, not evidence of live reconstruction.

One explicitly authorized launch reached Discovery Tour gameplay, unlike
Camera06. An earlier launcher process exited separately from the active game.
The isolated Steam client remained alive through arming, then exited with code
1 after the probe had already stopped. One changed run cannot separate the
routing effect from an intermittent client failure.

At the first native HOLD epoch (7553), the consumer's GPU choice stamp and
ticket read back as zero. The observer rejected the selection and stopped the
probe rather than trusting the callback or presenting an unverified result.
The next epoch requested a history reset. Two positive presented-handler
callbacks were recorded, but neither proves successful reconstructed output:
one key had four records with an invalid choice, the other lacked a consumer
record. No complete source/backbuffer/native/HUD image packets were captured.

A 12-second Metal System Trace was saved for diagnostic use. The final window
check failed after the isolated driver shut down during trace finalization;
post-capture module and image controls were incomplete. The strict live
attribution gate therefore remains rejected. Stock restoration and the 62
pinned file checks passed; no relaunch or performance measurement followed.
A subjective report of smooth gameplay does not establish a MetalFX benefit,
and frame generation remains outside this temporal-only test.

All eight trace tables exported successfully. The archived trace contains 592
requests and 592 handlers; 580 requests meet the preliminary independent
commit, encoder, GPU submission and IOSurface check. The full command linker
rejects an unverified GPU command or IOSurface write, and the independent
strict display inspector rejects the failed foreground window check. These
partial event counts are not verified displayed frames or FPS.

Next reproduce the zero first-HOLD stamp using the actual consumer path in a
game-free control. Check MRT1 coverage, write masks and effective binding,
deferred execution ordering, staging slot and copy/readback identity against
the known synthetic success. Distinguish an unwritten tag from a stale or
unexecuted copy; do not weaken the stamp, ticket or pixel controls. Only then
prepare another separately authorized isolated live correctness run. Direct
display attribution and matched live image quality remain prerequisites for
performance claims.

### January 1 follow-up

[Camera08 and Camera09](2027-01-01-consumer.md) recovered native and reconstructed GPU choices, tested camera transitions and compared three presentation windows. Direct display attribution remains open.
