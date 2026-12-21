# PixLite Mk3 DAW plug-in

Trigger a SHOWTime scene when the bass comes in. Draw the brightness through the build and fade it down for the verse. The PixLite plays the files from its microSD card, so you can close [SHOWTime Studio](https://www.advateklighting.com/en-us/tools/showtime-studio) before the show.

[Watch the Waveform session](https://advatekcommunitylabs.github.io/daw-plugin/#timeline) · [Download the Studio projects](https://advatekcommunitylabs.github.io/daw-plugin/#projects) · [Request beta access](https://advatekcommunitylabs.github.io/daw-plugin/#downloads)

## Availability

**0.5.3 is a development preview.** The source is available under the MIT licence. Public installers are still in testing.

The Windows x64 VST3 has been tested in Waveform 14 with a PixLite E16-S and A4-S Mk3 running firmware 4.0.0 and API v1.10. Testing in Ableton Live and Logic Pro is pending. Start with a mock controller and a spare project.

## Try it

1. Follow [your first four bars](FIRST_CUE.md) with the built-in mock controller.
2. For a real controller, [connect to a PixLite Mk3](docs/EDITOR.md#control-a-physical-pixlite) with API v1.10. Start at a low intensity.
3. In a VST3 host that passes MIDI to effects, [drag a scene clip](docs/EDITOR.md#place-a-scene-on-the-timeline-vst3-preview) onto a dedicated lighting track. You can also automate **Trigger** in either format.
4. Draw **Intensity** separately. Use one instance per controller.

A solid colour takes over from a scene or playlist. A new file cue takes over from the colour. Disarming stops new commands and leaves playback running.

[Editor reference](docs/EDITOR.md) · [Colour example](examples/README.md) · [Languages](LOCALISATION.md)

## Development

[Build from source](docs/development/BUILD.md) · [Windows tests](WINDOWS_TEST_PLAN.md) · [Mac tests](MACOS_TEST_PLAN.md) · [Contributing](CONTRIBUTING.md) · [Changes](CHANGELOG.md)

| Part | Location | Output and host |
| --- | --- | --- |
| Audio Unit v2 | [plugins/au](plugins/au) | `PixLite-SHOWTime-DAW.component` for Apple silicon, targeting Logic Pro |
| VST3 | [plugins/vst3](plugins/vst3) | `PixLite-SHOWTime-DAW.vst3` for Windows x64 and Apple silicon |
| Shared plug-in | [plugins/shared](plugins/shared) | Editor, automation parameters, audio passthrough, and project state |
| Shared PixLite core | [src](src) and [tests](tests) | Discovery, mock devices, cue scheduling, and portable tests |

## Licence

The original VST3 and AUv2 code and documentation are available under the [MIT licence](LICENSE). Keep the copyright and licence notice with copies. Advatek logos and the application icon are excluded. No trademark rights are granted.

[Third-party notices](THIRD_PARTY_NOTICES.txt) cover the plug-in framework, SDK and other dependencies. Inter uses the [SIL Open Font License](assets/fonts/Inter-OFL.txt).
