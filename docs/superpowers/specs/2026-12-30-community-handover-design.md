# MetalScaler community handover by 17 January 2027

A contributor with a clean checkout must be able to build and test the temporal core, understand the Odyssey hooks, and submit a tested change without the original lab or maintainer. A second contributor with compatible hardware should be able to reproduce the optional runtime experiment. Publish experimental source separately from any supported release.

## Source and licensing audit, 30 December

The audited MetalScaler base is research/odyssey-camera-continuity at 8177526b80cfddb72ec19b0a4e432ddb2d539b3e. Preserve its history and existing LGPL 2.1 text. Do not silently add an “or later” grant. The public CMake build compiles only version.cpp. The private core contains additional implementations and four passing test targets. Review each imported file against the public tree and the actual camera build. Record origin, author, license, local modifications, and the importing commit in a checked-in manifest. Hold any file with unclear rights outside both repositories.

| Material | Disposition |
| --- | --- |
| Original core, Odyssey observer, guards, normalization and route shaders | Import reviewed source only. Audit embedded arrays, generated includes and copied snippets. Generate shader includes from cleared source at build time. Exclude extracted game shaders and bytes. |
| [DXMT](https://github.com/3Shain/dxmt/tree/f9bff574266e135291e00099de2268738b1f72ce) | Retain upstream history, LICENSE, LICENSE.OLD, COPYING.LIB, per-file notices and dependency licenses. Current grant is LGPL 2.1 or later. Mark modified files with dates and preserve attribution. Respect upstream's AI contribution policy. No upstream submission is planned. |
| ReShade 6.8.0 | Local license has three BSD conditions. Pin external headers and retain copyright, conditions and disclaimer with redistributed material. Review bundled dependencies separately. |
| NVIDIA nvsdk_ngx.h | Local copy says LicenseRef-NvidiaProprietary. Exclude from Git, caches and artifacts. Require a separately obtained compatible SDK for affected targets. Verify lawful availability and exact version before calling the hook reproducible. |
| Other bridge headers and normalization helpers | Trace each include to a licensed source or document a user-supplied dependency. Private relative paths currently break a fresh checkout. |
| Runtime and user data | Exclude CrossOver files, game data, captures, saves, machine paths, credentials, signing material, private logs, installers and lab binaries. Use synthetic fixtures. |

Review staged files and history being published for secrets and third-party content. Review [LGPL obligations](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.en.html) for the actual linkage, notices, corresponding source, build scripts and relinking before any binary distribution. This inventory does not clear binary redistribution.

## Repository boundaries

1. **flixerdev/MetalScaler** owns the portable core, tests, game-specific hook source, optional Manager and reproducible toolchain instructions. Keep existing gameplay NGX unchanged. Use stock DXMT v0.81 NGX for the independent synthetic control. Direct COM stays isolated. Stock equivalence in the fixture does not establish live parity.
2. **flixerdev/dxmt** is a proposed experimental fork. Preserve upstream main and base a separate temporal branch on f9bff574266e135291e00099de2268738b1f72ce. The local snapshots have no Git ancestry. Against that reference both differ in 11 tracked files and add three source files. The scale70 copy also has an excluded .orig backup. Of the shared differences only d3d11_context_impl.cpp differs between snapshots, adding 1128×640 input for 1920×1080. Treat this as a comparison base, not proof of authorship. Manually isolate temporal hunks from profiling, unrelated build changes and FSR code. Keep only reviewed changes needed to reproduce the experimental path. Record upstream SHA, ordered changes, purpose, tests and rollback for each. If none qualify, document that finding and keep the fork at upstream.

The game hook belongs in MetalScaler so people can reuse it without maintaining a runtime fork. No new provider abstraction, frame generation, FSR expansion, denoising or HUD implementation.

## Runtime acceptance decisions

Use NGX for both sides of the comparison. Run the same 1128×640 to 1920×1080 sequence against the pinned upstream build and the experimental branch. Confirm loaded module hashes for each run. Keep the existing v0.81 result as prior evidence. If no patch qualifies, verify the upstream build and document the reason for omitting the patch comparison. A successful upstream run then satisfies the runtime gate.

For synthetic fallback, inject an invalid input or stale receipt and verify that the consumer receives the original native pixels byte for byte. Check that the rejected output cannot replace them, history is invalidated and the next valid sequence recovers with a reset. A rejection counter alone is insufficient. Verify display delivery separately for live claims.

## Baseline checks and acceptance

From a clean archive on macOS with CMake 4.5.1, Apple Swift 6.4.2, C++20 and Python 3.12.16 with NumPy 2.3.5, run in a disposable directory at the repository root.

```sh
set -eu
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
for source in tools/temporal/test_*.cpp; do
  exe="build/$(basename "$source" .cpp)"
  clang++ -std=c++20 -Wall -Wextra -Werror "$source" -o "$exe"
  "$exe"
done
python3 -B -m unittest discover -s tools/temporal
env -u MS_STOCK -u MS_CANDIDATE swift test --package-path Manager
```

Baseline CTest discovered zero tests. Five standalone C++ programs passed, 17 Python tests passed and Swift ran 14 with one private runtime test skipped. Four private core tests passed separately. Those four are absent from this public baseline.

Before handover require the following evidence.

- One documented offline verification command from a clean clone after dependency installation. Register core and guard tests with CTest and fail on zero discovery. Pin Python dependencies. Run portable checks in CI and Swift on macOS. Report skipped integration checks separately.
- A separate optional hook build using explicit SDK roots and a pinned MinGW toolchain. Remove private paths. Document each prerequisite, including how to obtain it, and verify missing inputs fail with actionable diagnostics. A clean machine must compile the hook without a game installation. Record source revisions, tool versions and hashes.
- Build the fork with documented upstream dependencies in a clean checkout. Compare unmodified and patched builds on the same synthetic 70% sequence with independent histories and equal resets. Require changing GPU-validated output, transition recovery, malformed-input rejection and native fallback. Keep the game optional and isolated. Document stock file hashes and restoration before enabling any live trial. Withhold performance claims until displayed frames can be attributed.
- Have an outside contributor follow only the published instructions and report exact commands, failures and skips. Demonstrate a change through a reviewed pull request. Document branch ownership, release procedure, dependency updates, unresolved issues and rollback in both repositories. Owner should designate a trusted backup with tested merge and release access before January 17. Without one, document fork-based continuation and mark official releases paused. Never share credentials.

## Delivery order

By January 2 finish provenance review. By January 6 extract the cleared buildable core and hooks. By January 11 validate both clean builds and CI. Reserve January 12–14 for independent reproduction and January 15–17 for fixes and handover. Prioritize a verified source handover if hardware, licensing or reviewer access blocks optional targets. Publish a clear list of missing components. Leave directory names, CI job layout and dependency tooling to the implementer.
