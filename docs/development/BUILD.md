# Build PixLite Mk3

Run commands from the repository root.

Use CMake 3.24+ and Xcode on Apple silicon, or Visual Studio 2022 Build Tools
on Windows. The portable core tests can be built without iPlug2.

```sh
cmake -S . -B build-core -DPIXLITE_BUILD_PLUGIN=OFF
cmake --build build-core --config Release
ctest --test-dir build-core -C Release --output-on-failure
```

## Build both formats on Apple silicon

```bash
bash scripts/build-mac.sh
```

This prepares pinned dependencies, builds arm64 AUv2 and VST3 for macOS 15+,
runs CTest, checks metadata and architecture and packages both bundles.
Use the [Mac checklist](../../MACOS_TEST_PLAN.md) to install and run auval.

## Windows x64 or a single format

Run `bash scripts/prepare-deps.sh` first (Git Bash on Windows). It prepares
the pinned iPlug2 and Steinberg sources in ignored `.deps/`. See the
[Windows and Mac VST3 commands](../../plugins/vst3/README.md) or the
[AUv2 commands](../../plugins/au/README.md). Leave `IPLUG_DEPLOY_PLUGINS`
off for isolated builds. Follow the [Windows checklist](../../WINDOWS_TEST_PLAN.md)
to stage the local ZIP and test in Waveform.

## Source map

- `src/api` handles read-only configuration, session identity and playback writes.
- `src/discovery` contains ADAR. `src/playback` owns leases, the worker and output arbitration.
- `src/automation` samples audio blocks without network traffic, allocation or waits.
- `plugins/shared` contains the editor, controls, parameter setup and state.
- `src/localisation` holds catalogues and translated status messages.
- `tests` separates unit tests, integration tests and a loopback simulator.
- `installers` holds per-platform packaging. `assets` contains branding and fonts.

Set the product version in the root CMake project. Change project chunk versions
only when the saved format changes, and preserve earlier reads.

## Qualification

Full host and hardware qualification remains open. The prototype observes the
trigger at audio block boundaries. A pulse contained entirely within a
block may be missed.

### Before beta

- On the intended bench build, record the exact firmware file and confirm
  that `GET /ver` advertises API v1.10. Verify the operator session,
  certificate trust, media listing, cue playback, and programmed pixel
  intensity authority before using the plug-in on a live installation.
- Run the mock projects on both hosts. Test editor closed, seek and loop,
  bypass, stop, project restore, freeze and offline bounce. Check that audio is
  unchanged and note which silent or suspended track configurations receive
  automation. Build and save the sample projects during the host tests.
- On wired Ethernet, verify discovery and two independent physical outputs.
  Measure visible onset for 100 cues in each host. The provisional target is
  zero missed or duplicate cues and a 95th-percentile onset within 100 ms.
  Inspect fades at the prototype's 20 Hz update cap and verify that a lost
  connection never causes a queued cue to play on reconnect.

## Editor assets

The shared native editor uses Advatek Brand Hub logos on light and dark
surfaces, following the Toolbox Frame Rate Lookup control styling. The header
uses Forma DJR Display when available and falls back to Inter SemiBold.
The controls and menus use the bundled static Regular and SemiBold faces
from [Inter 4.1](https://github.com/rsms/inter/releases/tag/v4.1) under the
[SIL Open Font License](../../assets/fonts/Inter-OFL.txt).
No commercial font files or web runtime are required. The Windows test
package includes the Advatek icon. Each DAW controls its own window and
taskbar icons.
