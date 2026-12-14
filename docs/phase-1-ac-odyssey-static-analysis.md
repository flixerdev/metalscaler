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

The add-on PE export table contains `DESCRIPTION` and `NAME`. Its strings include `ReShadeRegisterAddon`, `ReShadeUnregisterAddon`, `ReShadeRegisterEvent`, and `ReShadeUnregisterEvent`. Disassembly at RVA `0x13f0` enumerates loaded modules, calls `GetProcAddress` for `ReShadeRegisterAddon` and `ReShadeUnregisterAddon` (string references at RVAs `0x479e8` and `0x47a00`), then caches the matching module handle. This supports a runtime ReShade API discovery path. It does not yet show where this add-on registers itself or its event callbacks.

The add-on string table contains these NGX names:

`NVSDK_NGX_D3D11_Init`, `Init_Ext`, `Init_ProjectID`, `Shutdown`, `Shutdown1`, `GetParameters`, `GetScratchBufferSize`, `CreateFeature`, `EvaluateFeature`, `ReleaseFeature`, `GetFeatureRequirements`, `AllocateParameters`, `GetCapabilityParameters`, and `DestroyParameters`.

These are strings only; strings do not prove every function is looked up or called. The bundled `nvngx_dlss.dll` exports D3D11 `Init`, `Init_Ext`, `CreateFeature`, `EvaluateFeature`, `GetFeatureRequirements`, `GetScratchBufferSize`, `ReleaseFeature`, `Shutdown`, and `Shutdown1` (see its export table via `objdump -p`). The add-on additionally contains a `NVSDK_NGX_D3D11_Init_ProjectID` string, while that exact name was not in the listed bundled exports. It may be a function resolved from a different runtime or may be an unused compatibility string; this needs code-level call tracing.

Relevant NGX/DLSS strings in the add-on include `SuperSampling`, `SuperSampling.Available`, `SuperSampling.NeedsUpdatedDriver`, `DLSS.Feature.Create.Flags`, `DLSS.Enable.Output.Subrects`, `Depth`, `MotionVectors`, `Jitter.Offset.X`, `Jitter.Offset.Y`, `ExposureTexture`, `DLSS.Pre.Exposure`, `DLSS.Exposure.Scale`, color/depth/motion subrectangle keys, and `DLSS.Render.Subrect.Dimensions.Width/Height`. This establishes the presence of parameter-name strings, not their values or the exact argument structures used at each call.

Additional strings indicate the apparent capture strategy: `capture_taa_draw`, `taa_consts`, `g_depth`, `g_motion`, `TAA output`, `TAA cbuffer`, a “motion-vector decode shader,” fallback to zero motion, and jitter tracking from a TAA constant buffer. This strongly suggests shader/draw recognition plus resource capture and shader-assisted motion decoding. The specific hash/pipeline/draw predicate, resource formats and bindings, callback names, and per-call behavior have not yet been established from disassembly. The README and INI describe those behaviors, but they are supplied author documentation and are not independent binary proof.

Strings also show NVIDIA vendor gating (`vendor=...`, `is not NVIDIA ... DLSS will not be available`), adapter query errors, NGX path discovery through a registry and “QueryAdapterInfo,” runtime load errors, and a failure path reporting “DLSS not available.” The code strings name `NGXGetPathFromRegistry`, `NGXGetPathUsingQAI`, and `NGXLoadCoreLibrary`; they do not prove which branch is taken or the exact registry key/path. The add-on includes a message that it expects `nvngx_dlss.dll` next to `ACOdyssey.exe`.

NVAPI-related strings found in the add-on are `nvapi64.dll`, `nvapi_QueryInterface`, `NvAPI_Initialize`, `NvAPI_D3D_SetSleepMode`, `NvAPI_D3D_Sleep`, and `NvAPI_D3D_GetLatency`. The strings describe Reflex setup and fallback/error cases. No exact dynamically resolved NVAPI IDs, argument values, or failure return handling have yet been recovered. Reflex is explicitly a non-goal for the target bridge and should be treated as a no-op in a later phase, as requested.

## Preliminary call / gate table

| Call or gate | Evidence / location | Arguments established | Failure behavior established |
|---|---|---|---|
| `NVSDK_NGX_D3D11_Init*` | Add-on string table; bundled runtime exports listed above | Not yet recovered | String says “NGX init failed” and asks whether `nvngx_dlss.dll` is next to the game executable; exact branch and status handling unverified |
| `NVSDK_NGX_D3D11_GetParameters` / capability queries | Add-on string table | Not yet recovered | String says `NGX parameters failed` and exposes `SuperSampling.Available` / `NeedsUpdatedDriver`; return-value handling unverified |
| `NVSDK_NGX_D3D11_CreateFeature` | Add-on string table; runtime export exists | Not yet recovered | Strings include `feature created` and fallback to game's TAA; condition and exact failure mapping unverified |
| `NVSDK_NGX_D3D11_EvaluateFeature` | Add-on string table; runtime export exists | Parameter-name strings for color, depth, motion, jitter, exposure, dimensions and subrects; populated values unverified | Strings include evaluate timing/result and delivery-skipped paths; exact errors unverified |
| Vendor/adapter check | Add-on strings mention DXGI adapter and `vendor=0x%04X` | Exact comparison and adapter field not yet recovered | String says DLSS will be unavailable on non-NVIDIA device |
| NGX runtime path/load | `LoadLibraryW/ExW`, `GetProcAddress` imports; path/registry strings | Exact path, registry key, search order, and requested DLL name per branch not recovered | Strings indicate next-to-executable and registry/QAI paths plus “failed to load” outcomes |
| NVAPI Reflex | NVAPI names in string table | IDs / signatures / resolved function pointers not recovered | Strings show missing DLL/query interface/entry point/init failures disable Reflex |
| ReShade add-on registration | Export table exposes `NAME`/`DESCRIPTION`; code at RVA `0x13f0` probes loaded modules for ReShade registration exports | Callback list / event-to-callback mapping not recovered | Module discovery fails if no loaded module exposes both registration functions; add-on registration outcome not recovered |

## What remains unresolved before Phase 1 can be called complete

The requested complete event-to-callback map and exact TAA recognition/capture/jitter/NGX call argument trace require disassembly or decompilation with control-flow and cross-reference support. GNU `objdump` and `strings` are on `PATH`; `llvm-objdump`, `llvm-readobj`, and `winedump` are not. Capstone and `pefile` were installed under the workspace's temporary `work/phase1-tools` directory for read-only disassembly. That was enough to trace one ReShade-module discovery routine, but not the complete callback and dynamic NGX call graph. No behavior should be inferred from README prose alone.

Next safe static-analysis step: open the exact hashed add-on in Ghidra (or another PE decompiler), identify its actual initialization entry, follow `GetProcAddress`/`LoadLibrary*` call sites, resolve `ReShadeRegisterEvent` callback registrations, then trace each NGX/NVAPI function pointer and record function RVA plus the surrounding dataflow. Do not patch the binary. Preserve the hash above so later analysis is tied to this exact file.

## Upstream references

- [ReShade `include/reshade.hpp`](https://github.com/crosire/reshade/blob/main/include/reshade.hpp#L1058-L1087) declares `ReShadeRegisterAddon`, `ReShadeRegisterEvent`, and related add-on API functions.
- [ReShade add-on reference](https://github.com/crosire/reshade/blob/main/REFERENCE.md) shows registration through `reshade::register_event`.
- [NVIDIA DLSS SDK definitions](https://github.com/NVIDIA/DLSS/blob/main/include/nvsdk_ngx_defs.h) define NGX D3D11 and DLSS parameter names. They provide useful nomenclature for interpreting the add-on strings; they do not prove the binary passes correct values.

## Phase boundary

**Verified:** artifact types and hashes; PE import/export metadata; presence of NGX, DLSS parameter, TAA/motion/jitter, vendor-gate, runtime-loading, and NVAPI-related strings; D3D11 NGX exports present in the bundled DLL.

**Assumed:** none of the string-derived behavior is treated as an executed path. README/INI statements remain author claims until confirmed in code or runtime logs.

**Not done:** no game launch; no binary execution; no Phase 2 GPTK/DXMT shim export audit; no shim or setup-script implementation. Phase 1 remains partial until control-flow and callback mapping are recovered.
