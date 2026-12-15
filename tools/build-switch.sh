#!/bin/sh
# Builds the Switch .nro inside the devkitA64 container.
cd "$1" || exit 1
podman run --rm -v "$PWD":/src:Z -w /src docker.io/devkitpro/devkita64 bash -c '
set -e
export DEVKITPRO=/opt/devkitpro DEVKITA64=/opt/devkitpro/devkitA64
cmake -S . -B build-switch -G Ninja -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/Switch.cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DPSMODERN_ROM_TESTS=OFF
cmake --build build-switch --target psmodern 2>&1 | tail -60'
