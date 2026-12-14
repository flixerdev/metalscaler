# Roadmap

This is a gated research plan. Each stage ends with evidence that decides whether the next stage is worth doing.

## 0. Repository and prior-art baseline

- Keep the implementation status explicit; the current code is only a C++ build stub.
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
