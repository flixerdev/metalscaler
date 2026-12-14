# Roadmap

This roadmap is a sequence of research milestones, not a compatibility promise.

1. **Feasibility and landscape:** study MetalFX, DXMT, the Game Porting Toolkit, OptiScaler, and FSR4 Native macOS; document candidate integration paths, hardware/API requirements, licensing boundaries, and a reversible test setup.
2. **Standalone spatial-scaling prototype:** process a test image or texture with MetalFX; verify formats and color handling; measure GPU time and image quality.
3. **Backend integration experiment:** use an isolated development backend and test bottle to inspect the final color texture and presentation lifecycle.
4. **First end-to-end scaling demo:** process and present one compatible game's image at display resolution, preserve a clean original-frame fallback, then evaluate stability, pacing, image quality, and latency.
5. **Profiles and controls:** add scale ratios, output handling, sharpening research, and per-game configuration after the path is stable.
6. **Temporal research:** investigate access to depth, motion vectors, jitter, and history.
7. **Frame-generation research:** compare MetalFX interpolation and optical-flow experiments, including pacing and latency.
8. **Compatibility expansion:** explore additional backends only after the first path has measured results.
