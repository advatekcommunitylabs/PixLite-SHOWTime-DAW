# PixLite Mk3 language review

The shared VST3 and AUv2 editor uses 14 offline catalogues in
[src/localisation/locales](src/localisation/locales). English is the source. All 13 translations
start as **Beta** and need independent technical review. The badge only
applies to the selected language. It does not describe hardware qualification
or the release status of the plug-in.

| Locale | Language | Review |
| --- | --- | --- |
| en-US | English | Source |
| es-ES | Español | Beta |
| de-DE | Deutsch | Beta |
| fr-FR | Français | Beta |
| it-IT | Italiano | Beta |
| nl-NL | Nederlands | Beta |
| pl-PL | Polski | Beta |
| pt-PT | Português | Beta |
| ar | العربية | Beta |
| zh-CN | 简体中文 | Beta |
| zh-TW | 繁體中文 | Beta |
| ja-JP | 日本語 | Beta |
| ko-KR | 한국어 | Beta |
| sv-SE | Svenska | Beta |

## Technical review

1. Give a native-speaking lighting or music software partner the build,
   source and target catalogue, plus the editor checklist below. Ask for
   corrections by message key. Record locale, build, reviewer, organisation,
   date and any unresolved wording.
2. Review the intent of Arm, Disarm, Trigger, cue, playback takeover, fade,
   brightness and reconnection. Disarming stops new commands and can leave
   the last look visible. Preserve this distinction in each language.
3. Apply accepted wording to that locale in UTF-8. Use each English message key
   exactly once, in any order. Compilation fails on missing keys, duplicate
   keys or empty translations.
   Keep automation names verbatim, including within instructional text.
4. After independent sign-off on the corrected build, record the evidence
   and change only that language's beta flag in
   [Localisation.cpp](src/localisation/Localisation.cpp). Update this table and the expected
   review flags in the localisation test. Recheck the menu and selected
   badge. A successful build alone does not qualify a translation.
   Reopen review for material changes to technical instructions.

## Editor checks

Use a disposable session and a built-in mock. Do not use Find or a physical
controller. Record OS, host, format, build, zoom and screenshots of issues.

1. Open the globe, select System language and check the resolved language.
   Unsupported languages fall back to English. Try regional variants,
   including Traditional Chinese (Hong Kong) and Simplified Chinese.
2. Check all native names and Beta badges. Select each language, close and
   reopen the editor, and confirm the saved choice. Check keyboard selection,
   Escape, the theme switch and a second instance. Restore your original choice.
3. Check the four modes in light and dark. Read complete labels, warnings,
   tooltips and long cue names. Test accented letters, connected Arabic,
   right-to-left alignment, Chinese variants, Japanese and Korean. Check the
   Arabic layout for consistent hit targets, RGB channel order and filenames.
   The intensity fader keeps its low-to-high direction. Confirm that the OS
   has appropriate fonts for these scripts.
4. With the DAW stopped, arm the mock in Colour and apply red. Change
   languages. The accepted colour, level and arm state must stay unchanged.
   Repeat while disarmed and with a scene selected. No cue should fire.
5. Confirm the DAW still lists Trigger, Intensity, Red, Green, Blue, White, Extra and Colour Active.
   Save an automated project, change language, reopen the project and check
   its device, cue, fade, curves and disarmed state. The local language wins.

## Implementation notes

The system choice uses the first Windows or macOS preferred UI language.
The editor stores a language tag or `system` alongside `appearance.txt` in
the user application support folder under `Advatek/PixLite Mk3/language.txt`.
The native system password dialog can include operating-system controls
that follow the OS language. Controller firmware strings, IPs and filenames
are data. API requests, parameter IDs and project state stay unchanged.

The network worker returns structured status and measurements.
[EditorMessages](src/localisation/EditorMessages.cpp) maps those values to catalogue
keys in the editor. [EditorText](plugins/shared/editor/EditorText.cpp) selects
the rendering path using script metadata. Neither the audio callback nor
the network worker reads language preferences or formats translations.

The native text test checks that the platform produces non-empty, transparent
text masks for both weights of all five complex-script catalogues. This test
does not detect substituted glyphs, clipping, incorrect direction or poor
translation. Complete the editor checks before sign-off.
