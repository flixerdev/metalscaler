# MetalScaler — Research Pre-release: Real TAA Interception

December 15, 2026

MetalScaler has reached a major milestone: a real temporal anti-aliasing pass has been intercepted, its inputs captured, and its output successfully replaced in a D3D11 sample.

## What's new

- Backend-independent temporal interception core with input validation, history reset tracking and safe fallback.
- Real TAA interception in MSAAFilter 1.01 using ReShade API 20: scene color, history, motion and associated depth captured at 1280 × 720.
- Alternating ±0.125-pixel projection jitter observed in uploaded constants.
- A fixture backend replaced one resolve draw; diagnostic readback confirmed its marker reached the downstream history texture.
- Controlled DXMT tests verified replacement, fallback on missing jitter and recovery on the next frame.
- Separately, native FSR 4.1.2 INT8 Lite execution through DXMT was verified with Metal GPU captures and explicit fence handoff, without DLSS, NGX, NVAPI or MetalFX in that path.
- MetalScaler Trace provides local diagnostic logging and redacted summaries.

## What this means

The project is building a bridge that could let older games without native modern upscaling support use temporal reconstruction on Apple Silicon. The interception and FSR submission components have now been demonstrated separately.

## Known limitations and next steps

This is a research announcement, not a playable upscaling release. Real TAA inputs have not yet been connected to native FSR in a verified game run. Assassin's Creed Odyssey remains unverified: the ReShade/observer configuration encountered a startup access violation, and no Odyssey TAA draw has been confirmed. Next steps are to isolate startup, validate game-specific motion and jitter, connect the real temporal inputs to the scaler, and measure output quality and performance.

No FPS improvement, universal compatibility or frame generation is claimed. No proprietary mod binaries are included with this announcement.

See the [README](../../README.md) for technical findings and the development roadmap.
