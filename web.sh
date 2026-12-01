#!/usr/bin/env bash
# Build the web demo and serve it on http://localhost:8080 (--build-only: no server).
set -euo pipefail

cd "$(dirname "$0")"

if [ ! -f web/build/build.ninja ]; then
    emcmake cmake -S web -B web/build -G Ninja -DCMAKE_BUILD_TYPE=Release
fi

cmake --build web/build
echo "Web build: $(pwd)/web/build/demo/index.{html,js,wasm,data}"

if [ "${1:-}" != "--build-only" ]; then
    exec emrun --no_browser --port "${PORT:-8080}" web/build/demo/index.html
fi
