# Change log

## 0.5.3 (development preview)

- Send the programmed intensity operation before its level for compatibility with firmware 4.0.0.

- A VST3 MIDI input and a drag handle let performers place a named scene
  or playlist on a dedicated lighting track. An instance only recognises
  notes bound to files in its project. The last accepted filename appears
  in the armed editor.
- Projects with clip assignments use state version 5. Existing automation
  parameter IDs and the AU effect identity are unchanged. Projects without
  assignments continue to save version 4.

## 0.5.2 (private editor preview)

- Both header logos retain their native proportions and share one visible
  baseline when switching themes. The badge uses Forma DJR Display Bold
  where installed, with fallback fonts for other systems and scripts.
- The header pairs Disarmed, Armed and Blocked with distinct symbols.
  Arm output uses Advatek orange. After arming, Disarm stays in place
  with an outline and the available playback action takes the filled style.
- Arm and Disarm animate once over 260 ms. The state text changes immediately.
  The editor honours the operating system's reduced motion setting.
- Preset values, channel editing tips and the effect of Disarm appear
  above the intensity fader without covering nearby targets.
- Output rules, saved sessions and host automation parameters are unchanged.

## 0.5.1 (private test build)

- Drag a colour channel vertically, hold Shift for fine control or click to type.
- Channel values, percentages and the accepted colour readout use fixed digit positions.
  Confirming an unchanged value preserves the exact 16-bit preset.

## 0.5.0 (private test build)

- VST3 and AUv2 read up to 12 device presets, with independent RGB, W and X values.
- Colour Active controls timeline takeover. Add an Off to On transition to
  existing colour arrangements. Intensity remains independent.
- Existing parameter IDs are preserved. White, Extra and Colour Active are
  appended. Back up older projects before saving in the new format.
- Apple silicon and Windows builds now share version metadata and produce
  private test packages. See the [build guide](docs/development/BUILD.md).

## Earlier prototype work

The shared editor gained light and dark themes, 14 languages, colour fades,
mock controllers and API v1.10 file and intensity control. Translations
other than English remain in beta pending technical review.
