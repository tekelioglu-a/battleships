#!/usr/bin/env bash
# Build separate Debug/Release trees and package the verified Release binary.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
root="$PWD"
version_revision="${BATTLESHIPS_DEB_REVISION:-1}"
for config in Debug Release; do
    build="$root/build-package-${config,,}"
    cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE="$config" \
        -DBATTLESHIPS_ENABLE_PACKAGING=ON -DBATTLESHIPS_DEB_REVISION="$version_revision"
    cmake --build "$build" --parallel "${BUILD_JOBS:-2}"
    ctest --test-dir "$build" --output-on-failure
done
mkdir -p "$root/dist"
cpack --config "$root/build-package-release/CPackConfig.cmake" -G DEB -B "$root/dist"
