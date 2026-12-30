#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
: "${RESHADE_INCLUDE:?Set RESHADE_INCLUDE to ReShade 6.8.0 include}"
: "${NGX_INCLUDE:?Set NGX_INCLUDE to the NVIDIA DLSS SDK include directory}"
: "${DXMT_SOURCE:?Set DXMT_SOURCE to the DXMT checkout root}"
for header in "$RESHADE_INCLUDE/reshade.hpp" "$NGX_INCLUDE/nvsdk_ngx.h" "$DXMT_SOURCE/src/nvngx/nvngx.hpp"; do
    if [[ ! -f "$header" ]]; then
        echo "Missing required header: $header" >&2
        exit 1
    fi
done
compiler="${CXX:-x86_64-w64-mingw32-g++}"
command -v "$compiler" >/dev/null || { echo "Install MinGW-w64 or set CXX" >&2; exit 1; }
out="${1:-../../build/odyssey.addon64}"
mkdir -p "$(dirname "$out")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
{
    echo 'static constexpr char normalizeSource[]=R"shader('
    cat odyssey_normalize.hlsl
    echo ')shader";'
    echo 'static constexpr char routeSource[]=R"shader('
    echo '#define MS_SCALE70'
    cat odyssey_route.hlsl
    echo ')shader";'
} > "$tmp/odyssey_normalize.inc"
"$compiler" -std=c++20 -O2 -shared -static -Wl,--no-insert-timestamp \
    -DMS_JITTER -DMS_SHADOW -DMS_SCALE70 -I../../include -I"$tmp" \
    -I"$RESHADE_INCLUDE" -I"$NGX_INCLUDE" -I"$DXMT_SOURCE/src/nvngx" \
    odyssey.cpp -o "$tmp/odyssey.addon64" -ld3d11 -ldxguid -luuid -ld3dcompiler
mv "$tmp/odyssey.addon64" "$out"
shasum -a 256 "$out"
