# ngxGym on DXMT

Tested NIGos/ngxGym at fbaca339271f781f34855a608a5403b973ff332a (MIT), with headers from NVIDIA/DLSS at 9981c6350dc58c0ce21f024fd65e31e851c31689. The upstream host source was unchanged. The local MinGW build used a temporary SDK header copy whose parameter method order was adjusted to match DXMT's nvngx.hpp at f9bff574266e135291e00099de2268738b1f72ce. The Windows executable imports the eight lifecycle functions from the bottle's nvngx.dll. Five C parameter helpers delegate to that same parameter interface. Keep the two interface definitions matched to the backend build.

The local build inputs are in the workspace scratch directory under work/probe. ngxGym and the SDK headers are external dependencies. No NVIDIA feature DLL or static NGX runtime was used.

CrossOver Preview 27.0.0.41428 ran the host in an isolated x64 bottle with DXMT selected. An initial run completed 16 of 16 evaluations at 1280 × 720 to 1920 × 1080. A separate scenario selected quality preset 5, resized to 1280 × 720, recreated the feature without changing dimensions, then selected preset 2. All 32 evaluations succeeded and both host processes exited 0. The host listed the system32 nvngx.dll.

These results cover the D3D11 host and NGX lifecycle. ReShade add-on registration, capture of a temporal GPU pass in ngxGym, image quality and Odyssey compatibility require separate validation. The upstream dlss5-bridge runner verdict was outside the scope of these runs.

## ReShade and MetalFX capture

The DXMT bottle loaded ReShade 6.8.0.2 (x64) as the ngxGym directory's DXGI proxy. Use the same verified ReShade build from the Odyssey bundle locally, with no Odyssey add-on or NVIDIA feature DLL beside the test host. The proxy used `WINEDLLOVERRIDES=dxgi=n,b`. ReShade.log showed D3D11 device interception, swapchain runtime creation and runtime recreation after resize. The transition scenario again returned 32 successful evaluations out of 32.

With DXMT active and spatial swapchain scaling disabled, set `MTL_CAPTURE_ENABLED=1`, `DXMT_CAPTURE_EXECUTABLE=ngxGym` and `DXMT_CAPTURE_FRAME=6` for each run. Launch from the ngxGym directory inside the bottle. Each scenario rendered 16 frames and exited 0.

| Scenario | Render to output | NGX evaluations | Captured command stream | Captured resource delta |
| --- | --- | --- | --- | --- |
| `preset 5` then `frames 16` | 1920 × 1080 to 1920 × 1080 | 16/16 | One BeginScaler and one EndScaler | One metalfx-temporal-scaler |
| `preset 2` then `frames 16` | 1280 × 720 to 1920 × 1080 | 16/16 | One BeginScaler and one EndScaler | One metalfx-temporal-scaler |
| `nodlss` then `frames 16` | Output resolution | 0 | No scaler events | No temporal scaler |

Verified by inspecting each Metal GPU trace's `capture` command stream and `delta-device-resources-*`, rather than searching the resource type registry. The command pair and live temporal scaler resource appear together only in the two NGX captures. This confirms DXMT encoded MetalFX temporal scaling in the ngxGym frames with ReShade active. The earlier standalone probe verified output colors. These ngxGym captures do not establish Odyssey add-on behavior, game image quality, performance or GPU timings.
