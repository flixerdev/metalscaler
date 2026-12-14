# Validation plan

This document defines how to evaluate a candidate path. It contains no test results. Do not publish a compatibility or performance claim until the relevant run has been recorded and reviewed.

## 1. Capture the environment

For each run, record:

| Field | Record |
|---|---|
| Hardware | Mac model, chip, memory, power mode |
| OS and toolchain | macOS build, Xcode/Metal SDK, compiler |
| Game | title, edition/build, graphics API, save/scene, graphics settings |
| Compatibility stack | CrossOver/Wine build, bottle architecture, backend and exact backend revision |
| Display | display mode, refresh rate, HDR state, window/full-screen mode |
| Resolution | game's requested size, swapchain size, MetalFX input size, output/drawable size |
| Effect | API/algorithm, descriptor settings, enabled/disabled state |
| Measurement | tool, warm-up, sample duration, frame count, reported statistic |

Never infer the API/backend from a launcher setting alone. Capture a backend log or other direct indicator that identifies what ran.

## 2. Establish the baseline before changing the pipeline

1. Use a disposable development bottle and a known-good backend build.
2. Select a repeatable scene and fixed graphics settings; keep the game resolution and output mode documented.
3. Run with the candidate effect disabled and capture frame timing, output, and backend details.
4. Confirm the effect is actually off; an environment variable or UI toggle is not proof by itself.
5. Warm shader/pipeline caches separately from measured runs. Do not mix first-launch compilation stutter into steady-state effect timing.
6. Repeat baseline and candidate runs in an interleaved order where practical to reduce temperature, power, and scene drift.

## 3. Verify what image is being scaled

For a spatial-scaling experiment, use a diagnostic frame containing known dimensions, sharp edges, fine detail, text, and a color/gray ramp. Record:

- source texture dimensions and format;
- drawable/output dimensions and format;
- whether the game UI is part of the input image;
- whether a backend already performed swapchain scaling;
- color space, transfer function, HDR mode, and alpha handling;
- how resize and window-mode changes recreate resources;
- whether the effect output is the texture actually presented.

A screenshot at native display size alone cannot prove the internal render resolution or that a scaler ran.

## 4. Separate the metrics

Report these independently:

- GPU duration of the scaling/interpolation pass, where available;
- total game frame time, preferably a distribution rather than one average;
- displayed-frame interval/pacing, including missed or repeated intervals;
- CPU submission cost and GPU utilization if measured;
- memory use or additional full-size render targets;
- visual output at matched display size, with a stated capture method;
- input latency only when measured with a defined repeatable method.

Do not convert a reduction in source pixels into a claimed FPS gain. Do not label generated display cadence as the game's simulation or input rate.

## 5. Exercise failure and lifecycle paths

Before calling an integration stable, cover at least:

- first frame and history reset;
- pause/resume and scene transition;
- game resolution or drawable resize;
- windowed/full-screen transition;
- effect disabled, unsupported device, and scaler creation/encode failure;
- application exit and bottle restart;
- restore to the unmodified backend.

The failure path should pass through the original frame or fail the experiment visibly; it must not return stale or partially rendered output.

## 6. Decide whether to proceed

Set the acceptance criteria before collecting the result. Continue only if the experiment:

1. demonstrates a target behavior that current tools do not already provide;
2. preserves the original rendering path when disabled or unavailable;
3. has repeatable resource ownership and frame ordering;
4. produces a measured benefit that outweighs its cost for the target configuration; and
5. can be installed and restored without touching the user's daily environment.

If it fails one of these conditions, record the result and revise or stop the implementation plan.
