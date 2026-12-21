# Windows x64 VST3 in Waveform 14

Use a new disposable edit, a quiet 12 second stereo WAV, Node.js 22 or newer,
and the [Windows build and package instructions](plugins/vst3/README.md).
Keep controllers disconnected. Never use Find, enter a LAN address or type a
password during this test. The fixture simulates API v1.10 and firmware 4.0.0.
It cannot establish hardware, discovery, authentication or timing compatibility.

Run the [editor language checklist](LOCALISATION.md#editor-checks) with a mock
after scanning. Include both themes and at least one high DPI setting.

## Install and scan

1. Run the core tests with `ctest --test-dir build-vst3 -C Release --output-on-failure`
   after building the default Release targets including `pixlite_tests` and `pixlite_text_tests`. Record the commit and ZIP SHA-256.
2. Extract the ZIP to a fresh directory. From there run the following in PowerShell.
   Leave an existing installation alone. If one exists, use a separate test account
   or isolated scan directory and avoid registering two copies in one host.

   ```powershell
   $dest = Join-Path $env:LOCALAPPDATA 'Programs\Common\VST3'
   ./Install-PixLiteVST3.ps1 -Destination $dest
   ```

3. In Waveform, check Settings > Plugins. Accept Scan now only for the new
   PixLite bundle or scan its VST3 folder. Confirm **PixLite Mk3**
   appears as VST3, category Fx|Tools. Use Validate Selected and save its report.
   Validate File alone can succeed without registering the effect.
4. Insert the effect on the audio track before its output. Keep the track active
   and unmuted. Check that the editor opens disarmed and no output starts.
5. Before connecting, select **Cue + intensity**. Click the percentage beside
   the fader, type `37.5` and press Enter. Check that the display reads 37.5%,
   the fader moves and the host remains responsive. Click the percentage again,
   type `60` and press Escape. Confirm 37.5% is preserved. Repeat after
   connecting to the simulator while disarmed. Expect no output writes.
   Also check that double-clicking the fader opens the numeric field. The
   first click can move the handle before the field opens.

6. With a mock selected, toggle the sun or moon. Check every dropdown in both themes. Choose a playlist with the arrow keys and Enter, cancel a change with Escape, then dismiss a menu by clicking over Arm. Confirm the click only closes the menu. Reopen the editor and check the theme persists. Verify the selection, intensity and cue count stay unchanged when switching themes.

## Output controls in both themes

Repeat in a mock session with English, Dutch and Arabic. Keep the host stopped.

1. Compare the light and dark logos. The letter A should keep the same
   proportions and position when switching themes. Select Colour and hover over a swatch, then a channel. Look above the
   fader for the values or editing help. Check that no pop-up covers a
   neighbouring control. The header shows a hollow circle and Disarmed.
2. Arm once. The header changes to a filled dot and Armed. Disarm stays
   in the same position with an orange outline. Only Apply colour has a
   filled orange background. Hover over Disarm to see what it does.
3. Apply a colour. Disarm, change swatch and try Apply again. It must be
   disabled. Check that changing theme or language cannot re-arm output.
4. With the RGBWX simulator below, alternate the adjacent W and X slots
   ten times while disarmed. Pause on each before clicking once. Expect
   a matching ring, independent W and X values and no output writes.
5. If the host keeps the editor active while bypassed, bypass an armed
   instance. Check the pause symbol and Blocked label, disabled playback
   and available Disarm. Disarm before restoring the host.

6. With system animations enabled, watch the indicator fill and underline
   extend once on Arm, then retract on Disarm. The label must change
   immediately, including on rapid reversal. Reopen the editor or switch
   languages without replaying the transition. When system animation is
   disabled, expect the same final states without movement.

## Transport key regression

With the loopback fixture below running, keep the editor open. On a disposable
track with Trigger Off and Cue only, click Connect once. After the cue list
loads, press Space. Verify there is still exactly one version request. Stop
transport, select Intro.scn and click Arm output. Press Space with the editor
still focused. Verify the instance stays armed. Stop and confirm there are
no cue requests. Click Play Now once, then press Space and verify the count
stays at one. Disarm and press Space again. Output must remain disarmed.
Repeat the dropdown keyboard checks to confirm arrow keys, Enter and Escape
still work inside an open menu. Record whether the host accepts Space for
transport separately from the button behaviour.

## Loopback test

From the repo root, start the fixture in a separate PowerShell window.
Use a fresh log name per run. If either port is busy, stop the test and
identify the conflict. Do not terminate another service.

```powershell
node tests/simulator/PixLiteSimulator.mjs > "$env:TEMP/showtime-$([guid]::NewGuid()).jsonl"
```

Wait for both loopback addresses to be listening on port 80. Query totals
in a separate window using `curl.exe --noproxy "*" http://127.0.0.1/__snapshot`.
Repeat for 127.0.0.2. Record a baseline before each step.

1. Use **Enter IP** with `127.0.0.1` and connect. Verify firmware 4.0.0,
   a normal status, Intro.scn and Chorus.pl. Hidden.scn must be absent.
2. Select **Cue only**, Intro.scn, Once, 500 ms. Arm output, click Play Now
   once and disarm. Expect one accepted modePlayback and no progInt writes.
3. Select **Cue + intensity**. Set Trigger Off before starting. Draw two
   short On regions from 2 to 2.5 and 8 to 8.5 seconds, returning to Off
   after each. Set Intensity to 20% at 0 seconds, 80% at 5, and 40% at 10.
   Hold to 12. Enable automation read, arm and play through with the editor
   closed. Expect exactly two more cues and a rising then falling level
   ending at 102 of 255. The host may coalesce intermediate values.
4. Repeat with **Intensity only**. Expect level changes and zero new cues.
   Add another instance using 127.0.0.2 and Chorus.pl. Confirm independent
   totals. A second instance on the original MAC must not take control.
5. Bypass and render offline. Compare the audio to a dry render with identical
   settings and no dither. Expect no new writes during bypass or offline render.
   Run the separate [transport checks](plugins/vst3/README.md) for prefetch.
6. With transport stopped, disarm, select **Colour**, set 20% intensity
   and stage red. Arm and inspect `/__snapshot` before pressing Apply.
   Expect no new writes. Apply red, choose **1 s**, then tap blue. Check
   `color` reaches [0,64,255] via intermediate values and `colourWrites`
   increases. File cue count stays fixed. Retarget a fade and try Cut.
7. Draw a rising Colour Active edge after the first beat, then hold On.
   Automate Red, Green, Blue and Intensity with Trigger pulses. Use a 5 s
   manual fade and a one-bar DAW transition. Verify the DAW envelope ends
   on time, including with the editor closed. Repeat bypass, offline and
   stop checks. A POST to `/__fail-next` followed by a changed swatch
   should disconnect and disarm with no retries. Use loopback only.
8. Repeat on 127.0.0.2 with the RGBWX fixture. Check the second and third
   presets reach W-only and X-only (65535). Draw White and Extra independently.
   Run the [mixed timeline](examples/README.md) and check colour stops during
   the file sections while intensity continues. On a separate run set
   $env:PIXLITE_SIM_COLOUR to RGBW before launching the simulator. Expect
   four channels, with no Extra value on the wire.
9. Save, close and reopen the test edit. Check RGB and both fade settings. Confirm envelopes and cue choices
   remain and that replay before rearming produces no new writes. Disarm all
   instances and stop only this simulator with Ctrl+C.

Keep the host version, sample rate, buffer size, validator logs, edit, HTTP
log and counts together outside the checkout. Report each host and SDK test
separately. Record skipped checks and any errors verbatim.
