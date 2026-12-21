# PixLite Mk3 AUv2

The Logic Pro build produces `PixLite-SHOWTime-DAW.component`. Its Audio Unit identity
is `aufx PsTD AdLb`. The format entry point, configuration, and bundle plist
live here. The editor, parameters, and device behavior live in the shared
plug-in and core.

From the repository root on an Apple silicon Mac, prepare the pinned iPlug2
checkout from the [build guide](../../docs/development/BUILD.md). An AUv2-only build does
not need the Steinberg SDK.

```bash
cmake -S . -B build-au -G Xcode -DIPLUG2_DIR="$PWD/.deps/iPlug2" \
  -DPIXLITE_BUILD_PLUGIN=ON -DPIXLITE_BUILD_AU=ON -DPIXLITE_BUILD_VST3=OFF \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0
cmake --build build-au --config Release --target PixLite-SHOWTime-DAW-au
```

Follow the [macOS test plan](../../MACOS_TEST_PLAN.md) for installation,
`auval`, and Logic Pro qualification. Use `build-au/out` for this build.
