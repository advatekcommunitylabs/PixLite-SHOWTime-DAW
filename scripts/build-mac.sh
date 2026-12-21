#!/usr/bin/env bash
# Build and test both formats locally with pinned dependencies.
set -euo pipefail
cd "$(dirname "$0")/.."
[[ "$(uname -s)" == Darwin && "$(uname -m)" == arm64 ]] || {
  echo "Use a native Apple silicon terminal for this build." >&2
  exit 1
}
mkdir -p evidence
{
  sw_vers
  uname -m
  xcode-select -p
  xcodebuild -version
  cmake --version
  if [[ -d .git || -f .git ]]; then git rev-parse HEAD; fi
} | tee evidence/environment.log
bash scripts/prepare-deps.sh
cmake -S . -B build-mac -G Xcode -DIPLUG2_DIR="$PWD/.deps/iPlug2" \
  -DPIXLITE_BUILD_PLUGIN=ON -DPIXLITE_BUILD_AU=ON -DPIXLITE_BUILD_VST3=ON \
  -DIPLUG_DEPLOY_PLUGINS=OFF -DBUILD_TESTING=ON \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 \
  2>&1 | tee evidence/configure.log
cmake --build build-mac --config Release --target pixlite_tests pixlite_text_tests \
  PixLite-SHOWTime-DAW-au PixLite-SHOWTime-DAW-vst3 2>&1 | tee evidence/build.log
ctest --test-dir build-mac -C Release --output-on-failure 2>&1 | tee evidence/ctest.log
bash installers/macos/package.sh build-mac
