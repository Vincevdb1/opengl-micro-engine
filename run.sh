#!/usr/bin/env bash
# Build the demo and start it. Needs CMake, Ninja, GLFW and a C++ compiler.
set -euo pipefail

cd "$(dirname "$0")"

if [ ! -f build/build.ninja ]; then
    cmake -B build -G Ninja
fi

cmake --build build
exec ./build/demo/rollercoaster "$@"
