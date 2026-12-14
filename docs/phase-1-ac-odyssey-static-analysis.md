# Phase 1: AC Odyssey DLSS add-on static analysis

**Status:** partial static inventory, 14 December 2026. No game or supplied PE binary was executed. This report does not claim that the mod works under Wine/CrossOver.

## Scope and artifact identity

Analyzed the user-supplied archive directory on `/Volumes/Flixer_SSD/Lexar_SSD/Flixer_Downloads/Assassin's Creed Odyssey DLSS 466 1.0.1.1 2026-08-19T11-09Z h9d4qag2C/`. The directory contains the add-on, NVIDIA NGX runtime, ReShade proxy DLL, INI files, README, and third-party notices. `file` identifies the add-on, `nvngx_dlss.dll`, and `dxgi.dll` as PE32+ x86-64 Windows DLLs.

SHA-256 of inspected binaries:

| File | SHA-256 |
|---|---|
| `ACOdyssey-DLSS.addon64` | `b87f5b23f8b9886adba3bccbb5a4ac01dd4e09fd3003e88cc86b3e0b01533703` |
| `nvngx_dlss.dll` | `be6e434a94ca32499515eb62ca0e6c274526055d568d0426e4c652dcdfb6ee6e` |
| `dxgi.dll` | `37665c983427c88d8ab207dddfab798c52933157bf1585d96a14363419bc0ab4` |

The add-on PE timestamp is `2026-08-18 23:51:11 UTC` per `objdump -p`; an embedded string identifies build `ODY-006 (Aug 18 2026 23:51:09)`. These are metadata claims, not proof of provenance. The binary contains the PDB path `C:\Claude\dev\AC Odyssey DLSS\bin\Release\ACOdyssey-DLSS.pdb`.

For reproducible references, `strings -a -t x` reports **file offsets** (not RVAs): NGX D3D11 Init/Create/Evaluate/requirements names at `0x39d58`–`0x39e98`; device/vendor log format at `0x46dd0`; `ReShadeRegisterEvent` at `0x46f88`; `capture_taa_draw` at `0x47268`; TAA output recognition messages at `0x47370`, `0x47518`, and `0x47530`; representative color subrect keys at `0x4a080`/`0x4a0a0`; `SuperSampling.Available` at `0x4a698`; and NVAPI query-interface strings at `0x4c470`/`0x4c488`. The add-on entry-point RVA from `objdump -p` is `0x17c38`. These offsets identify the relevant data, not code locations that reference it.

## What the binary directly establishes

`objdump -p ACOdyssey-DLSS.addon64` reports direct imports from `KERNEL32.dll`, `USER32.dll`, and `ADVAPI32.dll`. It imports `LoadLibraryW/ExW`, `GetProcAddress`, and registry functions, among other Windows APIs. It does **not** list D3D11, DXGI, NVAPI, NGX, or ReShade functions as PE imports. Their names appear in strings, consistent with runtime lookup or loading.

The add-on PE export table contains `DESCRIPTION` and `NAME`; the earlier objective's claim that it exports `AddonInit`/`AddonUninit` does not match this file. The binary instead discovers the ReShade add-on API dynamically. Its strings include `ReShadeRegisterAddon`, `ReShadeUnregisterAddon`, `ReShadeRegisterEvent`, and `ReShadeUnregisterEvent`. Disassembly at RVA `0x13f0` enumerates loaded modules and calls `GetProcAddress` for the register/unregister functions. The initialization routine at VA `0x1800021c0` calls `ReShadeRegisterAddon` with API version 20, then registers events through `ReShadeRegisterEvent`. This matches ReShade 6.8.0's `RESHADE_API_VERSION` (20) and explains why the binary need not export `AddonInit`.

The add-on string table contains these NGX names:

`NVSDK_NGX_D3D11_Init`, `Init_Ext`, `Init_ProjectID`, `Shutdown`, `Shutdown1`, `GetParameters`, `GetScratchBufferSize`, `CreateFeature`, `EvaluateFeature`, `ReleaseFeature`, `GetFeatureRequirements`, `AllocateParameters`, `GetCapabilityParameters`, and `DestroyParameters`.

These are strings only; strings do not prove every function is looked up or called. The bundled `nvngx_dlss.dll` exports D3D11 `Init`, `Init_Ext`, `CreateFeature`, `EvaluateFeature`, `GetFeatureRequirements`, `GetScratchBufferSize`, `ReleaseFeature`, `Shutdown`, and `Shutdown1` (see its export table via `objdump -p`). The add-on additionally contains a `NVSDK_NGX_D3D11_Init_ProjectID` string, while that exact name was not in the listed bundled exports. It may be a function resolved from a different runtime or may be an unused compatibility string; this needs code-level call tracing.

Relevant NGX/DLSS strings in the add-on include `SuperSampling`, `SuperSampling.Available`, `SuperSampling.NeedsUpdatedDriver`, `DLSS.Feature.Create.Flags`, `DLSS.Enable.Output.Subrects`, `Depth`, `MotionVectors`, `Jitter.Offset.X`, `Jitter.Offset.Y`, `ExposureTexture`, `DLSS.Pre.Exposure`, `DLSS.Exposure.Scale`, color/depth/motion subrectangle keys, and `DLSS.Render.Subrect.Dimensions.Width/Height`. This establishes the presence of parameter-name strings, not their values or the exact argument structures used at each call.

### ReShade event registrations and callback addresses

Rizin analysis recovers the following event-to-callback map. Addresses are virtual addresses in the add-on image (preferred image base `0x180000000`); event names and values are checked against the versioned ReShade 6.8.0 header. The table proves registration, not that every callback is reached in the target game.

| Event value | ReShade event | Callback VA |
|---:|---|---:|
| 0 | `init_device` | `0x180001540` |
| 1 | `destroy_device` | `0x180001ab0` |
| 6 | `init_swapchain` | `0x180001d90` |
| 74 | `present` | `0x1800020d0` |
| 100 | `finish_present` | `0x180002130` |
| 11 | `init_sampler` | `0x18000ece0` |
| 13 | `destroy_sampler` | `0x18000ef00` |
| 47 | `push_descriptors` | `0x18000f5d0` |
| 26 | `init_pipeline` | `0x180008610` |
| 28 | `destroy_pipeline` | `0x180008820` |
| 2 | `init_command_list` | `0x180008880` |
| 3 | `destroy_command_list` | `0x180008900` |
| 70 | `reset_command_list` | `0x180008960` |
| 42 | `bind_pipeline` | `0x180008c90` |
| 52 | `draw` | `0x180009220` |
| 53 | `draw_indexed` | `0x180009220` |
| 55 | `draw_or_dispatch_indirect` | `0x180009230` |
| 20 | `map_buffer_region` | `0x1800094a0` |
| 21 | `unmap_buffer_region` | `0x180009630` |
| 16 | `destroy_resource` | `0x1800093d0` |
| 72 | `execute_command_list` | `0x1800089c0` |

The first group is registered in `fcn.1800021c0`; the second in `fcn.18000a480`. `draw` and `draw_indexed` share a callback. Event names and values are from [ReShade v6.8.0 `reshade_events.hpp`](https://github.com/crosire/reshade/blob/v6.8.0/include/reshade_events.hpp).

### Confirmed NGX evaluation parameter writes

At VA `0x180006720`, the add-on populates an NGX parameter object through typed setter wrappers. The visible dataflow passes `Color` from `[rdi]`, `Output` from `[rdi+8]`, `Depth` from `[rdi+0x18]`, `MotionVectors` from `[rdi+0x20]`, and jitter floats from `[rdi+0x28]` / `[rdi+0x2c]`. It writes `Sharpness` from `[rdi+0x10]`; `Reset` from `[rdi+0x3c]`; and `MV.Scale.X` / `MV.Scale.Y` from `[rdi+0x40]` and the next field, with a default-to-1.0 branch when scale is zero. Further writes include `TransparencyMask`, `ExposureTexture`, `DLSS.Input.Bias.Current.Color.Mask`, and GBuffer albedo, roughness, metallic, specular, subsurface and normals fields. These names and offsets are visible at `0x18000674d–0x1800068e0`; semantic units and caller-side validity still require tracing.

Strings and hooks suggest the capture strategy uses TAA draw recognition, pipeline/bind/draw/descriptor/resource callbacks, motion-vector decoding and TAA constant-buffer jitter tracking. Exact shader identity predicate, required descriptors, resource formats and jitter extraction are still under investigation. README and INI remain author documentation, not independent proof.

More specifically, `fcn.180004370` (called from bind-pipeline callback `0x180008c90`) keeps a bounded table of known TAA output resource pointers and labels newly observed targets with their width/height (`0x1800043e1–0x180004460`, log string at `0x180048170`). It compares current target dimensions against the remembered dimensions to classify a 1:1 DLAA target, a larger upscaled/display target, or an unusable relationship; the corresponding branches log `DlaaDelivery=2` and redirect / no-redirect decisions at `0x180004435–0x1800044a3`. This is evidence for topology and resource-history tracking. It does not by itself identify the TAA draw shader, and no shader hash has been established from this path. The sizeable handler `fcn.1800034d0` also queries ReShade device/resource interfaces and records capture diagnostics; e.g., its “new target” diagnostic is at `0x180003f59`, and its “motion-vector decode dispatched” diagnostic at `0x180003dba`.

Feature creation is handled by `fcn.180007760`. Before its indirect NGX `CreateFeature` wrapper call (`fcn.1800116c0`, callsite `0x180007a66`), it writes `Width`, `Height`, `OutWidth`, `OutHeight`, `PerfQualityValue`, `DLSS.Feature.Create.Flags`, and `DLSS.Enable.Output.Subrects=0` into the feature parameters (`0x1800079ca–0x180007a4e`). Input/output dimensions are preserved in globals for later evaluation. The wrapper returns a `0xbad00000`-class status on missing function pointer; caller detects that class at `0x180007a6d–0x180007a7b`, marks feature state unavailable, releases the temporary output object if present, and logs creation failure (`0x180007bf3–0x180007c38`). On success it records the feature and logs `feature created` at `0x180007bcf`. The preset selection uses input/output scale thresholds stored as floats near `0x18004d71c`; labels are decoded through a lookup table at `0x180049200`, but the complete mapping is not asserted here.

Evaluation is driven by `fcn.180007cc0`. It gates on initialized device/feature/parameter state, checks the output width and height in the supplied frame packet against the dimensions saved at feature creation (`0x180007d17–0x180007d86`), and copies the packet's resource references, jitter, and reset flag into a working structure. Its call to `fcn.180006720` at `0x180008098` builds the NGX parameters described above. An NGX failure status (`(status & 0xfff00000) == 0xbad00000`) sets the sticky disabled flag at `0x1800080f3`; the handler logs the failure and “falling back to the game's own TAA for the rest of this session” (`0x1800080f3–0x18000812a`). The packet offsets are established by load instructions in this function; exact C++ source types, resource formats, jitter convention, and `Reset` value semantics are unknown.

Strings also show NVIDIA vendor gating (`vendor=...`, `is not NVIDIA ... DLSS will not be available`), adapter query errors, NGX path discovery through a registry and “QueryAdapterInfo,” runtime load errors, and a failure path reporting “DLSS not available.” The code strings name `NGXGetPathFromRegistry`, `NGXGetPathUsingQAI`, and `NGXLoadCoreLibrary`; they do not prove which branch is taken or the exact registry key/path. The add-on includes a message that it expects `nvngx_dlss.dll` next to `ACOdyssey.exe`.

NVAPI-related strings found in the add-on are `nvapi64.dll`, `nvapi_QueryInterface`, `NvAPI_Initialize`, `NvAPI_D3D_SetSleepMode`, `NvAPI_D3D_Sleep`, and `NvAPI_D3D_GetLatency`. The strings describe Reflex setup and fallback/error cases. No exact dynamically resolved NVAPI IDs, argument values, or failure return handling have yet been recovered. Reflex is explicitly a non-goal for the target bridge and should be treated as a no-op in a later phase, as requested.

## Preliminary call / gate table

| Call or gate | Evidence / location | Arguments established | Failure behavior established |
|---|---|---|---|
| `NVSDK_NGX_D3D11_Init_ProjectID` | Dynamic resolution routine `fcn.180010f70`; selected initializer `fcn.180011840` at `0x18001189c–0x180011920` | Project/common-init structure is assembled; exact field semantics remain unresolved | Missing function pointer returns `0xbad0000c`; caller marks NGX unavailable and logs initialization failure |
| `NVSDK_NGX_D3D11_GetParameters` / capability queries | Add-on string table | Not yet recovered | String says `NGX parameters failed` and exposes `SuperSampling.Available` / `NeedsUpdatedDriver`; return-value handling unverified |
| `NVSDK_NGX_D3D11_CreateFeature` | Add-on string table; runtime export exists | Not yet recovered | Strings include `feature created` and fallback to game's TAA; condition and exact failure mapping unverified |
| `NVSDK_NGX_D3D11_EvaluateFeature` | Frame handler `fcn.180007cc0` calls parameter builder at `0x180008098`; builder call goes through resolved NGX pointer | Frame packet resource objects at `arg2+0/+8/+0x10`, dimensions at `+0x20/+0x24`, jitter at `+0x28/+0x2c`, reset at `+0x30`; must match created output dimensions | NGX error class at `0x1800080e7–0x1800080f1` latches DLSS disabled and logs error/fallback to game TAA for rest of session |
| Vendor/adapter check | Add-on strings mention DXGI adapter and `vendor=0x%04X` | Exact comparison and adapter field not yet recovered | String says DLSS will be unavailable on non-NVIDIA device |
| NGX runtime path/load | `LoadLibraryW/ExW`, `GetProcAddress` imports; path/registry strings | Exact path, registry key, search order, and requested DLL name per branch not recovered | Strings indicate next-to-executable and registry/QAI paths plus “failed to load” outcomes |
| NVAPI Reflex | NVAPI names in string table | IDs / signatures / resolved function pointers not recovered | Strings show missing DLL/query interface/entry point/init failures disable Reflex |
| ReShade add-on/event registration | VA `0x1800021c0` and `0x18000a480`; API version 20 | Callback addresses are listed above | Event setup depends on successful ReShade discovery and add-on registration; exact status propagation remains under review |

## What remains unresolved before Phase 1 can be called complete

Still to recover: the actual TAA draw predicate (and whether a hash is involved), exact resource bindings/formats for color/depth/motion/exposure, jitter extraction and units, NGX Create/Evaluate call sites and complete arguments, full NGX loading/search order, all vendor/capability gates, and NVAPI IDs/signatures. The event map, known-output tracking logic and parameter writes are recovered, but these missing paths prevent calling Phase 1 complete. GNU `objdump`, `strings`, and Rizin are available for read-only analysis. No behavior is inferred from README prose alone.

Next safe static-analysis step: open the exact hashed add-on in Ghidra (or another PE decompiler), identify its actual initialization entry, follow `GetProcAddress`/`LoadLibrary*` call sites, resolve `ReShadeRegisterEvent` callback registrations, then trace each NGX/NVAPI function pointer and record function RVA plus the surrounding dataflow. Do not patch the binary. Preserve the hash above so later analysis is tied to this exact file.

## Upstream references

- [ReShade `include/reshade.hpp`](https://github.com/crosire/reshade/blob/main/include/reshade.hpp#L1058-L1087) declares `ReShadeRegisterAddon`, `ReShadeRegisterEvent`, and related add-on API functions.
- [ReShade add-on reference](https://github.com/crosire/reshade/blob/main/REFERENCE.md) shows registration through `reshade::register_event`.
- [NVIDIA DLSS SDK definitions](https://github.com/NVIDIA/DLSS/blob/main/include/nvsdk_ngx_defs.h) define NGX D3D11 and DLSS parameter names. They provide useful nomenclature for interpreting the add-on strings; they do not prove the binary passes correct values.

## Phase boundary

**Verified:** artifact types and hashes; PE import/export metadata; ReShade API version and complete event-to-callback registration map; NGX `Init_ProjectID` resolution and missing-function failure code; concrete NGX evaluation parameter names and frame-structure offsets; D3D11 NGX exports present in the bundled DLL.

**Assumed:** none of the string-derived behavior is treated as an executed path. README/INI statements remain author claims until confirmed in code or runtime logs.

**Not done:** no game launch; no supplied binary execution; no Phase 2 GPTK/DXMT shim export audit; no shim or setup-script implementation. Phase 1 remains partial because TAA matching/capture, remaining NGX arguments, runtime discovery, capability/vendor checks and NVAPI IDs are not fully traced.
