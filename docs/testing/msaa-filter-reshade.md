# MSAAFilter ReShade test record

## Scope

MSAAFilter ran in the designated CrossOver Preview bottle with D3DMetal and ReShade 6.8.0.2. MetalScaler Trace monitored the sample's ReShade log. The diagnostic add-on was not present in this capture.

## Observed

- ReShade loaded through the local DXGI proxy and created its runtime for the D3D11 sample.
- The swapchain path had previously logged 1280 × 720, single-sample output. The sample was set to no MSAA for the controlled temporal-input test.
- The mstrace session recorded 147 ReShade events and two DXGI DLL load messages.
- Two repeated CreateDXGIFactory2 E_FAIL warnings were grouped in the summary.
- No NGX return codes or GPU capture files were present.

## Status and next evidence

This verifies ReShade log interception and mstrace capture in the test bottle. It does not establish that the TAA resolve shader's four inputs were identified or that native FSR executed. The ReShade probe add-on needs to correlate the four SRV handles and render target at the fullscreen resolve draw, then record formats, dimensions, sample counts, and the relevant constant-buffer values. Until that is captured, the D3D11-to-Metal resource handoff remains unverified.

No game-specific paths, machine identifiers, raw logs, or proprietary binaries are included in this report.
