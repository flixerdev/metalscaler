#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
build="${MS_BUILD_DIR:-build}"
cmake -S . -B "$build" -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --config Release --parallel 4
ctest --test-dir "$build" -C Release --no-tests=error --output-on-failure
python3 -B -m unittest discover -s tools/temporal
if [[ "$(uname -s)" == Darwin ]]; then
    env -u MS_STOCK -u MS_CANDIDATE swift test --package-path Manager
fi
