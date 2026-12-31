# Odyssey reconstruction and frame generation implementation plan

**Goal** — Demonstrate stable 70% game density, MetalFX Temporal and one generated midpoint per eligible pair at 1080p on Apple Silicon.

**Architecture** — Keep the game's native history and HUD. Validate the scene at execution, then pass the same frame's pre-HUD color, depth, motion and camera metadata to interpolation. Use one presentation owner for both outputs. Preserve a prompt real-only path when a midpoint is infeasible.

**Scope** — These are proposed tasks for the private D3D11/DXMT lab. Paths below are relative to the lab source or the corresponding DXMT checkout. The public repository contains the app, research scaffold and documentation. See the [handoff](handoff.md), [MFG-Unlocker source review](research/mfg-unlocker.md) and [validation plan](validation-plan.md).

## January 1, 2027

The [Attika test](research/2027-01-01-consumer.md) confirmed temporal selection but showed lower presentation throughput than either native TAA window. First measure the cost of the second render target and asynchronous readbacks with matched camera framing and alternating test order. Keep camera-cut pixel checks and direct display attribution open. Frame generation remains paused.

## Earlier priorities — December 29, 2026

Approximate engineering effort for the next phase:

1. **70% — MetalFX Temporal.** Check the four draws observed after the SDR composite. The [game-free reproduction](research/2026-12-29-presentation-boundary.md) isolated a proxy device mismatch. Retain the native scene, history and HUD until the live evidence agrees.
2. **20% — FG1 (2×).** Use the [archived request and swap analysis](testing/fg1-single-owner.md) to compare nominal and 2 ms earlier work starts at 144 Hz. Hold acquisition order, the single owner, presentation targets and the 1 ms reserve fixed.
3. **10% — Profiling.** Measure GPU work, texture copies, waits and displayed pacing after visible reconstruction passes correctness checks. Defer combined integration until both independent paths pass.

FG3 scheduler development and active FSR4 optimization are deferred. Preserve their existing research and rollback points. The detailed tasks below remain the technical acceptance criteria; they are not an instruction to execute in numerical order. Prioritize stock temporal replay and live fallback/motion checks before FG optimization, and leave broader engine support until the primary path is reliable.

## Global constraints

Use an isolated copy with pinned wrapper, DXMT and observer versions. Preserve the prior build and traces. Use the same game build, Low AA, SDR, fixed display mode, stable camera and warmed caches. Record settings, actual texture dimensions and real versus generated displays. Restore stock and verify hashes after each run. Keep source, captures and raw logs from the lab private.

The thresholds below are proposed acceptance gates. Compare matched windows with the same scene and workload. Use at least three alternating off/on pairs of 30 seconds for performance decisions. Report failed and excluded samples. Count a missing display as a failure unless the trace identifies a deliberate skip.

## P0 — Validate the stock bridge and independent presentation

The [December 27 architecture investigation](research/2026-12-27-metalfx-architecture.md) established the stock DXMT NGX entry point. The [Odyssey replay](research/2026-12-27-stock-dxmt-temporal.md) tested captured inputs, silent rejection and history ownership. Keep the private reference and pause FG3 scheduler development.

### First experiment — Stock DXMT temporal replay

- [x] Compare actual stock and private outputs on consecutive normalized Odyssey frames. Test transfer, depth, jitter and motion perturbations with fixed input bytes. Check same-size stream interleaving and explicit reset.
- [x] Reproduce the stale-output case with an invalid motion format and a missed clear. Compare the protected diagnostic composite against current native RGB, preserved alpha and a synthetic HUD.
- [x] Localize the peak at the 1608×904 stone rim. Check history, jitter and motion controls against the same crop.
- [x] Verify independent device isolation and shared-context contamination after handle recreation.
- [x] Audit 1608×904 signed pans against measured depth and jitter. Check archived native history continuity.
- [x] Validate both motion axes on 1128×640 gameplay and join native history to the SDR submission.
- [ ] Limit the stock shadow adapter to one compatible stream and reject ambiguous ownership. Track a moving object independently and check depth reprojection at 1128×640.
- [x] Exercise the game’s SDR shader in the replay host with a synthetic HUD. Verify full RGBA on seven protected faults and a stale-output control.
- [x] Replay the captured t85 HUD and t86 scene through the SDR shader on stock DXMT. Verify seven protected faults and reset recovery.
- [x] Verify the offscreen shadow routine against captured inputs and native replay output in the game-free host.
- [x] Reproduce stock Discovery Tour gameplay twice, then run the proxy alone and the known observer. Verify 24 consecutive captures and 23 native history pairs. [Startup evidence](research/2026-12-27-stock-dxmt-temporal.md#delayed-launch-and-observer-controls--27-december-2026)
- [x] Confirm the actual SDR target, post-draw history and [same-process stock NGX shadow](research/2026-12-28-live-metalfx.md) in Attika.
- [x] Reproduce the old rejection with a known matching texture. Distinguish direct rendering, intermediate copies, later changes on the same resource and deferred submission. Verify final bytes and release before resize.
- [x] Reproduce the proxy mismatch live and match 12 consecutive SDR snapshots to DXGI buffer zero.
- [ ] Establish the pixel contribution of the four later draws before testing scene selection.
- [ ] Choose the earliest safe scene input that retains downstream composition. Test at the SDR consumer only if all readers and later writers are accounted for. Keep presentation read-only during discovery.
- [ ] Repeat fault tests at the live SDR draw. Require current stock RGB, preserved alpha and UI, no stale pixels and reset on recovery. Retain native passes until every history consumer and fallback is accounted for.
- [ ] Attribute GPU cost by pass. Remove only a proven redundant copy or conversion per comparison. Use the same native density for the control. Require a measured benefit before promoting the route.

Use the [validation plan](superpowers/plans/2026-12-27-stock-dxmt.md) for the next checks. The FG work below is independent of temporal replacement. D3DMetal 4.0b4 reported both features disabled in the bare probe. Require a positive control in a supported title before considering a D3DMetal adapter.

### 1. Diagnose independent FG at 100%

**Progress** — The revised candidate reached Discovery Tour. An early Odyssey launch fault and a later Steam shutdown overflow were observed in separate processes. Three 30-second pairs yielded zero generated displays from 4,154 eligible submissions. Both gates remain open. See the [live validation report](testing/odyssey-fg-pacing.md).

- [x] In `tools/fg/host.m` instrument `fg_capture`, `fg_present` and the completion handler. In `tools/fg/fg_trace.py` extend `join` and `report` with frame ID, acquisition wait, GPU completion, requested time, display time, skip reason and outstanding count. Include a monotonic input-event timestamp where available. Keep the existing direct-present joins.
- [x] Add cases to `tools/fg/test_trace.py` for repeated IDs, missing callbacks, zero times and a stalled second drawable. Run `python3 -m unittest discover -s tools/fg`. Require ambiguous joins to fail and valid generated displays to fall between adjacent real frames.
- [ ] Inspect the archived Wine exception chain before launching. Identify the faulting thread, repeated frames and last successful boundary. Compare a native control and FG run using a fresh pinned copy. Track guest exit, outstanding callbacks and teardown separately. Require clean exit and zero pending work. A recurrence blocks integration until localized. A single clean exit leaves the original cause open.
- [ ] Measure input-to-displayed-real time from a synchronized input marker and visible response. Report P50/P95 and uncertainty. Distinguish this proxy from physical input-to-photon timing, which requires external measurement. Use [drawable display time](https://developer.apple.com/documentation/metal/mtldrawable/presentedtime) for the display endpoint.

### 2. Bound presentation delay

Both launches peaked at one reservation and eventually drained. The first two-second stop check failed during timing. Replay showed only 107 of 4,094 rejected submissions could meet the deadline at completion even without extra work. The [standalone timing experiment](testing/fg-coordinated-presentation.md) showed ordered pairs without a callback prerequisite and a cost in real-frame delay. The [standalone follow-up](testing/fg-metalfx-presentation.md) verified stall fallback and bounded missing-handler recovery in the standalone presenter. Actual interpolation consumed 6.21 ms median GPU activity. The full trial yielded 56 of 59 midpoints and the warmed spacing error reached 10.44 ms P95. The 2.8 ms reserve yielded 108/118 midpoints against 111/118 at 1 ms. The [December 27 phase trial](testing/fg3-phase-2026-12-27.md) matched 118/118 aligned midpoints and 114/118 reference midpoints. Aligned spacing error reached 10.44 ms P95 in one run. Retain the 1 ms reference. Hold phase fixed and compare it with a single owner of both drawables using Apple’s offscreen presentation model. Verify event ordering, cleanup and the deadline at presentation before considering a host change. Test the case where a handler never arrives. A delivered callback with a zero timestamp is a different failure. The candidate uses one reservation through GPU completion and display callbacks. It requests the optional drawable outside the encoding thread. Verify that this leaves enough drawable capacity for the next real frame. Measure the effect of a missing callback on admission and confirm that stopping releases the spare and drains pending work. Check whether a late frame can overtake a scheduled real present.

- [x] Add deterministic cases to `tools/fg/test.c` for late GPU completion, acquisition timeout, pending pairs, duplicate capture, reset, resize, failed command buffer and shutdown. Simulate a 100 ms stall and a refresh change. Run `clang -Wall -Werror tools/fg/test.c -o "$LAB_SCRATCH/fg-gate"` and the resulting executable. Set `LAB_SCRATCH` to a new scratch directory first.
- [ ] In a standalone harness, test one producer and one presenter with the same four-tick workload and a three-drawable layer. Compare full delivery, spacing, real delay, missing handlers and drain against the archived reference. Stop before a new host if the gates fail.
- [ ] Only after a successful comparison, assess the minimum DXMT handoff needed to transfer both presents. Use the last scheduled real target, measured cadence, current readiness and queue capacity. Use actual displays for validation and drift checks without requiring the previous callback at submission. In `host.m` keep one pending pair at most. Skip an infeasible midpoint and release the real frame promptly. Reset after discontinuities and drain every outstanding callback on teardown. Check `src/dxmt/dxmt_presenter.cpp` at drawable acquisition, `src/d3d11/d3d11_swapchain.cpp` at Present and the frame-latency fence, and `src/dxmt/dxmt_command_queue.cpp` at retirement. Preserve one game-frame accounting event per real frame.
- [ ] Require zero duplicate or reversed presents, zero synthetic frames across a reset and zero intentional hold on a rejected pair. In steady windows target at least 95% of eligible pairs, combined P95 below the native real-frame P95 and real display rate within 10% of the matched control. Report P99 and input delay even if cadence improves. Stop if the P95 input-to-real proxy increases by more than one baseline display interval.

### 3. Prove Scale70 fallback and motion

Run these checks with the stock bridge first. Use the private path for comparison and fault isolation.

- [ ] Extend `tests/odyssey.cpp` and `tools/odyssey/test_burst.py` with missing, reordered, replayed and duplicated lists, invalid geometry, stale epoch, provider rejection and device change. Run `python3 -m unittest discover -s tools/odyssey` and `ctest --test-dir "$LAB_BUILD" --output-on-failure` against the fresh private build. Set `LAB_BUILD` to its CMake build directory.
- [ ] Trace `tools/temporal-probe/odyssey.cpp` at `draw`, `submit_pass` and `odyssey_secondary` through `odyssey_shadow.inc` at `Shadow::deliver` and `encode`. A recorded replacement can outlive a rejected delivery. Test two distinct consecutive scene patterns with the second submission rejected. Require the second frame's native scene and untouched HUD, zero stale pixels and one composite. Exercise the whole-list failure separately from the per-pixel sentinel in `odyssey_route.hlsl`.
- [ ] Establish a current-frame stock source before any substituted read, or defer the binding decision to execution. Check the void `TemporalUpscale` entry in `src/d3d11/d3d11_context_impl.cpp`, the encoder in `src/dxmt/dxmt_context.cpp` and host acceptance in `src/winemetal/unix/metalscaler_fsr.c`. A returned call alone cannot certify successful output. If the stock source cannot be guaranteed, retain the native draw. Preserve RT1/2 history and restore bindings on every exit.
- [ ] Compare actual b6 jitter and the decoded previous-minus-current vector in `odyssey_normalize.hlsl` against independently projected static points. Test a stationary view, signed horizontal and vertical pans, sky, a moving object and a cut. Check depth direction, active extent, pixel units, reset epoch and disocclusion at borders. Require correct sign on both axes, zero nonfinite accepted samples, median static-point error below 0.5 input pixel and no history across cuts. Compare aligned edge and rooftop luma against native in a fixed view. Treat jitter mismatch and missing lists as hypotheses until correlated with flicker.

### 4. Validate the 70% geometry in isolation

- [ ] Parameterize `tools/fg/probe.m` for 1128×640 depth and motion with 1920×1080 color and output. Use the known 16-pixel translation with motion expressed in input pixels. Require an 8-pixel midpoint within one display pixel on an interior crop, successful device checks and zero GPU errors. Test both axes and repeat with a reset. See [descriptor dimensions](https://developer.apple.com/documentation/metalfx/mtlfxframeinterpolatordescriptor) and [motion convention](https://developer.apple.com/documentation/metalfx/mtlfxframeinterpolatorbase/motionvectorscalex).
- [ ] In `tools/fg/host.m` derive and validate both input dimensions at `fg_capture` and `setup`. Recreate snapshots and the interpolator on incompatible changes after draining the previous owner. Reject mismatched formats, usage, queue, fence or camera metadata. Test a 70% native reconstruction control using a verified full-size pre-HUD scene. The native RT0 at this density is only 1344×756. Account separately for the cost and transfer curve of any conversion to 1080p.
- [ ] Replace the mutually exclusive experiment selection in a new lab build only. Inspect `tools/odyssey/build-observer.sh`, `tools/odyssey/launch.sh` and `tools/fg/build.py`. The current FG branch uses the exposure slot for stock scene transport and bypasses temporal evaluation. The combined path needs a distinct, ordered handoff. Verify that no texture is reused while referenced.

### 5. Combine only after the preceding gates

Establish an independent benefit from each path before adding a combined mode.

- [ ] Feed the accepted 1080p pre-HUD reconstruction and matching normalized depth, motion, jitter and camera into the standalone interpolator. Use the final drawable as composited UI. Preserve native history. Reset both histories on route changes. Suppress FG on rejection, stale inputs, resize or a missing composite.
- [ ] Compare native, Temporal alone, FG with native reconstruction and the combined path at 70%. Apply the pacing gates above. Count real and generated swaps separately. Check HUD edges, menus, subtitles, cuts and newly exposed geometry. Require no stale frames, no duplicated HUD, no generation across resets, clean exit and verified rollback. Publish the exact configuration and uncertainty before changing compatibility status.

## P1 — Improve cost and stability

- [ ] **GPU budget.** Use `tools/odyssey/stages.py`, `metrics.py` and `tools/fg/fg_trace.py` to attribute normalization, native resolves, reconstruction, conversion, snapshots and interpolation. Compare GPU interval unions and real-frame times. Test one copy reduction at a time with the lifetime checks above. Keep a change only if median GPU activity falls by at least 0.5 ms without a worse P95 or image regression.
- [ ] **Motion confidence.** Add a sampled reprojection check to the normalization path and compare it with a known camera pan, moving foreground and occlusion. Require zero false accepts in the invalid fixture set. Collect asynchronously and budget less than 0.25 ms median GPU overhead. Keep camera-only motion diagnostic until independently moving objects are handled.
- [ ] **Compatibility.** Extend the existing observer trace in `odyssey.cpp` and offline checks in `tools/odyssey/burst.py` with bounded resource lifetimes and read/write edges. Predict the known scene, depth and motion without shader IDs. Require at least 95% agreement on eligible held-out frames, zero false substitutions in menus and zero stale selections on resource reuse. Keep the observer passive.

## P2 — Broader engine support

- [ ] Test discovery on a second D3D11 title with a different engine and a manually labeled reference. Require the same confidence and rejection gates before enabling any routing. Prefer supplied inputs. Treat each backend as a separate ownership contract.
- [ ] Prototype picture-based motion and HUD classification on synthetic sequences first. Include moving objects, translucent overlays, lighting shifts and cuts. Reject ambiguous regions. Require improvement over camera-only error and a measured cost within the real-frame budget before live testing.
- [ ] Evaluate engine-specific resolution controls only where the game exposes a reversible setting. Test request, observed viewport, history and restoration through a menu transition. Require exact restoration after disable and failure.

## Rejected approaches

- Driver spoofing, vendor hook offsets, proprietary models and Windows swapchain replacement do not supply DXMT's Metal resource contract.
- Back-buffer scaling alone loses the pre-HUD boundary and cannot reduce upstream rendering work.
- Suppressing native resolve passes risks history and fallback corruption. Revisit only with a proven replacement for every output.
- Unconditional camera vectors, a fixed presentation delay and automatic selection by texture dimensions alone fail on moving objects, stalls and ambiguous targets.

## Earlier milestones

The original research gates below remain useful for new backends. The [release notes](releases/v0.2.0-alpha.7.md) supersede the initial project-status description.

## 0. Repository and prior-art baseline

- Document the public scaffold and the scope of any experimental integration.
- Pin the DXMT revision and read its swapchain scaling implementation and config.
- Record the target game's API, backend, game resolution, output resolution, and current behavior in an isolated test bottle.
- Compare D3DMetal's supported scaler path and DXVK/MoltenVK's resource boundary.

**Exit evidence:** a short report states exactly what existing software already provides and identifies one unmet requirement. If no requirement remains, stop feature development and publish the findings.

## 1. Characterize image scaling

- Verify the source and output dimensions with a fixed test pattern.
- Compare MetalFX spatial output against a same-resolution baseline.
- Record format, color-space, alpha, resize behavior, and GPU pass time on the actual development Mac.
- Keep effect time distinct from game frame time.

**Exit evidence:** repeatable captures and timing data; no claim of game support yet.

## 2. Select one integration experiment

- Choose a backend only after the baseline and source review.
- Document the exact hook/extension point, texture owner, synchronization contract, failure fallback, and restore procedure.
- Work only in a separate backend build and test bottle.

**Exit evidence:** a design review shows the experiment can be disabled and rolled back without touching the user's everyday setup.

## 3. End-to-end proof

- Demonstrate one compatible title and one pinned backend configuration.
- Verify source/output resolution, image correctness, resize behavior, frame pacing, latency, and fallback.
- Publish the exact setup and limitations.

**Exit evidence:** repeatable result on a fresh test bottle and an honest compatibility entry.

## 4. Decide product scope

Only after an end-to-end result should the project consider profiles, a UI, sharpening controls, additional backends, temporal reconstruction, or frame interpolation. Each feature needs its own input contract and validation plan. Compatibility expansion follows demonstrated support, not the roadmap label.
