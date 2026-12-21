# PixLite Mk3 VST3

The VST3 build produces `PixLite-SHOWTime-DAW.vst3`. This folder owns the VST3
entry point, render and bypass handling, and platform bundle resources.
The editor, parameters, and device behavior live in the shared plug-in and
core.

Prepare the pinned iPlug2 checkout and Steinberg SDK from the
[build guide](../../docs/development/BUILD.md). From the repository root on macOS:

```bash
cmake -S . -B build-vst3 -G Xcode -DIPLUG2_DIR="$PWD/.deps/iPlug2" \
  -DPIXLITE_BUILD_PLUGIN=ON -DPIXLITE_BUILD_AU=OFF -DPIXLITE_BUILD_VST3=ON \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0
cmake --build build-vst3 --config Release --target PixLite-SHOWTime-DAW-vst3
```

On Windows, run from PowerShell with Visual Studio 2022 Build Tools:

```powershell
cmake -S . -B build-vst3 -G "Visual Studio 17 2022" -A x64 `
  "-DIPLUG2_DIR=$($PWD.Path.Replace('\','/'))/.deps/iPlug2" -DPIXLITE_BUILD_PLUGIN=ON `
  -DPIXLITE_BUILD_AU=OFF -DPIXLITE_BUILD_VST3=ON
cmake --build build-vst3 --config Release --target PixLite-SHOWTime-DAW-vst3
```

Use `build-vst3/out` for the artifact. Follow the
[macOS test plan](../../MACOS_TEST_PLAN.md) for Ableton Live qualification.

## VST3 transport regression check

Use a simulator and a saved scene in **Cue + intensity**. Open an active
stereo instance, connect, arm, then close the editor. Monitor the simulator's
request log and compare the input and output audio samples.

1. Start with Trigger high and intensity at 20%. Seek from Off into On,
   then loop three times over Off, On, On. Expect just three cue requests.
2. Bypass while sending Off and On at 92%. Resume with Trigger high at 20%,
   then send Off followed by On. Expect just one more cue.
3. Send Off, On, Off during offline rendering at 65%, 66%, 67%, then in
   prefetch at 95%, 96%, 97%. Also switch from real-time setup to prefetch
   using only the current ProcessData mode at 85%, 86%, 87%. Allow time for
   the worker after each block. Expect zero writes in these modes.
4. Resume real-time playback at 40% with Trigger On, then Off, then On.
   Save and restore, then cross the cue again without rearming. Expect five
   cues total and only two programmed levels (51 and 102). Audio must match.

A host that cannot force both prefetch cases requires a VST3 SDK test host
for step 3. Unit tests of the cue engine alone cannot exercise the wrapper.

## Windows test package

From a clean checkout, build Release using the commands above, then run
`./installers/windows/Package-PixLiteVST3.ps1 -BuildDirectory build-vst3 -OutputDirectory build-package`.
Use a fresh output directory outside the source tree or under an ignored build directory.
Extract the ZIP and run `./Install-PixLiteVST3.ps1 -Destination <isolated-folder>`.
The installer refuses an existing bundle. Use the scan folder containing
the complete bundle. The build manifest records the source commit and module SHA-256.
The hash checks transfer integrity. The package is unsigned.

For a repeatable end-to-end test, follow the [Waveform 14 procedure](../../WINDOWS_TEST_PLAN.md).
