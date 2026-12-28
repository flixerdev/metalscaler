# Live MetalFX shadow in Odyssey · 28 December 2026

The isolated Discovery Tour process evaluated stock DXMT's NGX path on 12 consecutive frames in Attika. The game kept its native draw. The separate MetalFX output, converted scene and SDR composite matched a game-free replay byte for byte after correcting jitter precision. The next boundary is the final swapchain buffer.

## Live capture

The [previous controls](2026-12-27-stock-dxmt-temporal.md#delayed-launch-and-observer-controls--27-december-2026) established the launch route. The new tests used the same M4, CrossOver Preview 27.0.0.41531, stock DXMT, Steam build 17083392, 1920 × 1080 SDR, Low AA and 70% density. A power interruption ended the first attempt during launcher startup. The isolated files were restored and checked before retrying. The retry loaded the observer and resized the swapchain, then stayed black until the 240-second limit. Both DXMT workers were waiting in the sample. The cause remains open.

The revised observer associated the post-draw copies with the recorded passes at list close. It discarded pending copies on a recording context reset and rejected overflowed lists. The presenting context had to receive both copy-bearing passes in order in the same epoch. The capture-only run reached the Attika HUD after about 209 seconds. The shadow run reached it after about 164 seconds. Both used the same delayed request with a 300-second bound and the Ubisoft overlay disabled.

| Gate | Capture only | Live shadow |
| --- | ---: | ---: |
| Consecutive frames | 12 | 12 |
| RT1 equal to current native RT0 | 12/12 | 12/12 |
| RT1 equal to next t89 | 11/11 | 11/11 |
| RT2 equal to next t90 | 11/11 | 11/11 |
| Expected four passes and t85/t86 bindings | 12/12 | 12/12 |

Both runs captured the same SDR resource generation throughout each burst. Its view and allocation were format 28, 1920 × 1080. The scene and history were 1344 × 756. Color, motion and depth were 1128 × 640. Each packet passed the same-context execution check and contained finite inputs. The shader sequence linked the native scene to t86 and the HUD to t85. These observations establish the SDR draw target. Its relationship to the final swapchain buffer needs a separate check.

## Shadow output and recovery

The observer used one immediate context and one NGX feature. It passed linear RGBA16F color, reversed R32F depth, RG16F motion, unit motion scale and pre-exposure, and the recorded jitter. The first frame reset history. The next 11 accumulated continuously. The process loaded builtin NVNGX and the pinned DXMT modules. The observer verified the output after clearing it to a sentinel, then ran the SDR shader on a separate target with diagnostic sampler and brightness settings.

An initial game-free test exposed alpha differences on all ten accepted frames. The final selection now takes alpha directly from the current native SDR capture. In the corrected replay a skipped evaluation and invalid motion format both preserved the complete native RGBA image. NGX returned success on the invalid format, but the output retained the sentinel. Both subsequent evaluations reset history and matched their independent reset references. All ten accepted frames preserved alpha and opaque HUD pixels.

All 12 live evaluations passed the output check. Each changed between 1,791,764 and 1,877,941 pixels in the shadow composite. All 2,073,600 alpha bytes and 1,256 fully opaque HUD pixels matched native on every frame. This tests opaque HUD coverage. Partial transparency and the game's exact sampler and brightness settings still need validation.

## Jitter precision

Two independent game-free replays using the six-significant-digit metadata matched each other exactly. Against the live output, the last frame differed in 388,162 half-float channels with a maximum absolute error of 0.03857. Reconstructing the eight vertical offsets at float precision reduced that to 31,348 channels. Increasing the third phase from 0.3888888955 to 0.3888889551 produced exact agreement on all 12 frames across three outputs. Those offsets were inferred from the recorded sequence and output comparison. Future captures record nine significant digits so that the original float values round-trip directly.

The burst uses blocking diagnostic readbacks. It establishes live reconstruction and a replay match for this scene. Gameplay quality, delivered frame rate and input latency require independent measurements.

## Guarded presentation trial

The final build retrieved the D3D11 back buffer through DXGI GetBuffer and required matching resource identity before comparing the current buffer with the captured SDR pixels. It also checked that all 16,200 thread groups completed both validation and selection. The first launch stopped during startup for an ABI correction. The next ended before gameplay after a Steam webhelper stack overflow. The same corrected build reached Attika on retry.

All 12 evaluations passed, with identical alpha and opaque HUD pixels. The resource check failed on all 12 presents. The gate skipped the byte comparison and issued zero replacement writes. The result leaves two possibilities open. The SDR target may be intermediate, or the back buffer may have failed retrieval or descriptor checks. Log these outcomes separately, identify the final writer and verify the actual presented image before attempting another replacement. All isolated deployments passed restoration checks.
