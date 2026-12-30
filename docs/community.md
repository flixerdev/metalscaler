# Community build and maintenance guide

Use the [offline quick start](../README.md#build-and-test) from a clean clone. The CI workflow runs it on macOS and Linux. Expect nine CTest targets and 17 Python tests. macOS adds 13 Swift tests and one skipped test for the optional private runtime fixture. The test runner deliberately clears fixture environment variables. No game, Wine prefix, graphics device or private files are required for these checks.

## Build the Odyssey add-on

Use Bash and MinGW-w64 with x86_64-w64-mingw32-g++ 16.2.0. The build was checked on macOS. Obtain the SDKs separately under their own terms. Keep them outside the project. The NVIDIA headers are proprietary. ReShade 6.8.0 uses a three-condition BSD license. Preserve its notices when redistributing covered material. See the [source inventory](source-inventory.md) and [LGPL 2.1](../LICENSE). Review licensing and relinking obligations before distributing binaries.

From the MetalScaler root, run these commands once in a fresh workspace.

```sh
git clone --branch v6.8.0 --depth 1 https://github.com/crosire/reshade.git ../reshade
git clone --filter=blob:none --sparse https://github.com/NVIDIA/DLSS.git ../dlss
git -C ../dlss sparse-checkout set include
git -C ../dlss checkout --detach 9981c6350dc58c0ce21f024fd65e31e851c31689
git clone --branch research/temporal-handover --recursive https://github.com/flixerdev/dxmt.git ../dxmt
git -C ../dxmt checkout --detach 991b7faae379e98218d2764bf594c2c3851ed458
git -C ../dxmt submodule update --init --recursive
export RESHADE_INCLUDE="$(cd ../reshade/include && pwd)"
export NGX_INCLUDE="$(cd ../dlss/include && pwd)"
export DXMT_SOURCE="$(cd ../dxmt && pwd)"
hooks/odyssey/build.sh
file build/odyssey.addon64
```

ReShade v6.8.0 resolved to 18deaa52de0c425a78b329e9cb3c497281cd00ec. The build generates shader includes in a temporary directory and prints the output hash. Record each build's hash and compiler version. Different checkout paths produced different hashes in local builds. The add-on is a 64-bit PE DLL. Its NGX calls resolve at runtime. Compilation verifies the interface and linking only.

## Runtime verification

Follow the [DXMT build guide](https://github.com/flixerdev/dxmt/blob/research/temporal-handover/docs/MetalScaler.md). The fork retains upstream DXMT with a separate documentation branch. The private FSR geometry changes are outside this temporal path. The earlier stock v0.81 NGX fixture is evidence for that version only. The current source build still needs GPU validation.

Use a separate disposable prefix with a licensed game installation and ReShade add-on support. Record the stock module hashes and preserve a clean prefix before testing. The hook checks the executable name and the 70% Odyssey pass layout. The play-on file in the prefix's C:/MetalScalerTiles directory enables reconstruction. Keep it absent during startup. Confirm actual gameplay, the expected window and mapped runtime modules before arming. Remove the file to disarm. Stop on validation or watchdog failures. Close the game and discard the test prefix to restore stock.

Check camera and projection changes, moving HUD, native history, and recovery after invalid submissions. Record submitted frames, accepted GPU outputs and displayed frames separately. Use an attributable displayed-frame control before comparing speed. The offline checks do not prove live rendering or performance.

## Continuing development

Start with [contribution guidance](../CONTRIBUTING.md). Use a topic branch and a pull request with the exact compiler, dependency revisions, test commands, failures and skipped checks. For changes to the hook, include a clean compile and the output hash. Keep the two repositories pinned together by updating this guide when the DXMT revision changes. Keep upstream main intact. Revert individual changes with Git and re-run the offline suite.

The current priorities are synthetic GPU output and fallback verification on the pinned runtime, an independent clean build, and displayed-frame attribution. The [handover design](superpowers/specs/2026-12-30-community-handover-design.md) specifies the acceptance criteria. The project owner controls official releases. Until a backup maintainer has tested merge and release access, contributors can continue through forks and reviewed patches. Publish experimental source with its evidence and limitations. Keep private captures, credentials and proprietary runtime files out of commits.
