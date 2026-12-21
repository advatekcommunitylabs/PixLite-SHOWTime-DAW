# PixLite Mk3 macOS test plan

Qualify the Community Labs prototype on an Apple silicon Mac using **AUv2 in Logic Pro** and **VST3 in Ableton Live**. Use a separate test project in each host. Run the mock checks first. The physical control checks require an authorized PixLite Mk3 bench.

## 1. Build and install

Use macOS 15 or later, native Apple silicon versions of both hosts, full Xcode with its command-line tools selected, Git, and CMake 3.24 or later. Record each host's exact version from its About window. If a host is missing, run the other one and mark the missing host **Blocked**.

Start from a clean checkout of the repository on branch `main`. The script builds and tests both formats, validates the bundle architecture and metadata, and creates a local ad hoc signed ZIP. It does not install anything.

~~~bash
git clone https://github.com/advatekcommunitylabs/PixLite-SHOWTime-DAW.git
cd PixLite-SHOWTime-DAW
git rev-parse HEAD
bash scripts/build-mac.sh
~~~

If you already have a clean checkout, run the last two commands from its root. Record the SHA and keep the logs in `evidence/`. Check that the local package records this revision in `COMMIT.txt` before installing.

With Logic and Live closed, run the following from the project root. The installer checks both bundles and refuses an existing file or symlink. Preserve existing installs before retrying. This build is for local testing, without distribution signing or notarisation.

~~~bash
set -euo pipefail
mkdir -p evidence
package=$(mktemp -d)
ditto -x -k build-mac/PixLite-Mk3-*-macOS-arm64.zip "$package"
cat "$package/COMMIT.txt"
test "$(cat "$package/COMMIT.txt")" = "$(git rev-parse HEAD)"
bash "$package/install.sh"
auval -v aufx PsTD AdLb 2>&1 | tee evidence/auval.log
~~~

Require a successful AU validation result. If macOS blocks either bundle, save the exact error and the output of `codesign -dv --verbose=4 "/path/to/bundle"` before changing anything. If Logic reports failure, rescan just **PixLite Mk3** in Plug-in Manager. [Apple Audio Units guide](https://support.apple.com/guide/logicpro/lgcp22a0dab0/mac) · [Apple plug-in troubleshooting](https://support.apple.com/en-gb/122179)

## 2. Prepare the same project in each host

- **Logic Pro.** Insert **PixLite Mk3** as an **Audio FX** Audio Unit on a stereo audio track. Show track automation and select the plug-in's `Trigger` and `Intensity` parameters in **Read** mode. [Logic Pro automation curves](https://support.apple.com/en-ae/guide/logicpro/lgcpb1a3f099/10.7/mac/11.0)
- **Ableton Live.** Enable the VST3 system folder in **Settings > Plug-Ins**, then rescan. Load the **VST3** entry on a stereo audio track in Arrangement View. Unfold the plug-in parameters or use **Configure** if needed. Use Arrangement automation. [Ableton Live plug-in manual](https://www.ableton.com/en/manual/using-plug-ins/)
- Set **120 BPM, 4/4, 48 kHz, and a 128- or 256-sample buffer** where available. Record the actual settings. Use a repeatable, non-silent audio region across bars 1 to 5. Disable clip warping, normalization, or automatic fades where they would affect audio comparison.
- Assign **Stage left (mock)** and **Intro.scn**. Choose **Cue + intensity** on both instances for the combined tests. Set Trigger Off at bar 1, On at bar 2, and back Off at bar 3. Use a stepped change or closely spaced points. Draw Intensity at 20% at bar 1, 80% at bar 3, and 40% at bar 5. Set the cycle from bar 1 up to bar 5.
- The displayed count is per arming session and resets on disarm. Capture **before and after counts** and compare the difference. Record the intensity shown in the status strip, which is the simulated output.

## 3. Run and record each test in both hosts

| ID | Action | Expected result |
| --- | --- | --- |
| M00 | With a mock selected, toggle the sun or moon. Check every dropdown in both themes. Choose a playlist with the arrow keys and Enter, cancel a change with Escape, then dismiss a menu by clicking over Arm. Confirm the click only closes the menu. Reopen the editor and check the theme persists. Verify the selection, intensity and cue count stay unchanged when switching themes. | The Advatek wordmark retains its proportions and baseline. Both palettes have legible labels and menus, the selected row has a checkmark and output remains disarmed. |
| M00a | With a mock selected, check Colour in both themes. Hover over adjacent swatches and channels. Arm, hover over Disarm, apply and disarm. Repeat in Dutch and Arabic. | Hints appear above the fader without covering targets. A hollow circle and Disarmed change to a filled dot and Armed. Disarm keeps its position with an orange outline. Only Apply colour is filled when armed. Disarming restores the hollow circle and disables Apply colour. |
| M00b | With a mock selected, alternate Arm and Disarm, then reopen the editor. Check on a Mac with Reduce Motion enabled where available. | Text changes immediately. With motion allowed, the underline extends and retracts once, with no looping or replay on opening. Reduce Motion gives the same end states immediately. |
| M01 | Open the editor, choose the mock and cue, wait while disarmed, then arm. With transport stopped, press **Play Now** once and move Intensity to 25%, then 75%. | Selection and arming do not fire a cue. The button adds exactly one. The reported level follows both manual values within one percentage point. |
| M02 | Play from bar 1 through bar 5, cycling off. Repeat with the editor closed and reopen it after stop. | Each pass adds exactly one cue. Holding Trigger On adds no further cues. The visible intensity rises and falls with the envelope. The closed-editor pass still fires. |
| M03 | Start inside the On section. On a separate pass, start at bar 1 and seek into the On section before crossing the trigger normally. Then start from bar 1 with cycle on and watch three complete passes. | Starting or seeking into On adds zero. The three full cycles add exactly three. Returning to Off permits the next rising edge. |
| M04 | With the plug-in armed, stop during the On section and wait five seconds. Compare the count and intensity from before and after the wait. Then disarm and replay a full pass. | No delayed cue after stop. The mock output holds its last value while stopped. Disarmed playback adds zero cues. |
| M05 | Keep the instance armed. Bypass it in Logic or deactivate the device in Live before bar 1, play across the cue, stop, restore the plug-in, and inspect the count. Also re-enable during the On section in a separate pass. | The bypassed pass adds zero. Re-enabling into an already-high value adds zero. A subsequent full, enabled pass adds one. |
| M06 | Add a second active track and instance. Try arming **Stage left** there while the first instance owns it. Then choose **Stage right (mock)** and **Chorus.pl**. Set its only trigger at bar 3 and its intensity to a distinct value. While playing, watch both. | The duplicate target stays disarmed with a conflict message. Each distinct instance fires once at its own bar and keeps its own level. |
| M07 | Save the two-instance project while armed, close it, and reopen it. Check both instances before playback. Play without arming, then arm and replay from bar 1. | Both selections and automation lanes survive. Each instance restores disarmed. Unarmed playback adds zero. After re-arming, each instance fires once. |
| M08 | With the instance armed and stopped before the cue, run Logic offline Bounce or Live Export Audio/Video over bars 1 through 5. Repeat using the host's track Freeze command if available. Record the before/after counts. | Offline processing adds zero observable cues. Record whether the instance stayed live or the host recreated it or reset its counter. If the counter cannot be compared, mark the check **Inconclusive** and note why. |
| M09 | Export the same audio range once with the effect enabled and once bypassed. Use identical PCM WAV settings and disable normalization and dither. Import the two exports sample-aligned, invert one track's polarity on both channels using the host's stock plug-in, and sum at unity. | The exports null to silence. If they do not, record the peak residual and verify alignment and identical export settings before filing it. |
| M10 | Move the plug-in to a silent or empty track and try a normal cue pass. If available, repeat with a muted track. Record behavior separately from the active-track baseline. | Record which track states process automation and which suspend it. The active-track results remain the qualification baseline. |
| M11 | Stop and disarm. Select Colour, 20% and red. Arm mock. Change swatches before pressing Apply colour. Apply red, then choose 1 s and tap blue. Tap white halfway through. | No colour before Apply. Red cuts in, the next transition shows intermediate RGB and the final target is 255, 255, 255. The strip shows the target. Try Cut and custom 0, 0, 0. |
| M12 | After one beat switch Colour Active from Off to On and hold it. Draw Red down and Blue up over two bars with Green at 0. Automate Intensity independently and leave a Trigger pulse. Run with Colour fade at 5 s. Close and reopen the editor mid-pass. | RGB follows the lanes without an extra five seconds of smoothing. Trigger has no effect. Repeat stop, seek, bypass and offline checks for RGB. |
| M13 | Save and reopen in Colour, then switch back to a cue mode. Check a copy of a pre-colour project too. | Reopens disarmed. RGB, cue, mode and both fades survive. Old Trigger and Intensity lanes keep their assignments. |
| M14 | In Cue + intensity run the [mixed example](examples/README.md). Seek into a held On and try simultaneous Trigger and Colour Active edges. | Two file starts on a normal pass. No takeover on seek. Trigger wins a tie. Intensity continues through all changes. |

**Language checks.** Run the [editor language checklist](LOCALISATION.md#editor-checks)
in both Logic AUv2 and Live VST3. Record both results separately. Confirm the
native text test passed before visually checking Arabic and East Asian scripts.

**Repeatability run.** With one armed instance on the active track, cycle the four-bar section until 100 cue crossings have occurred. Count crossings independently of the plug-in status, using a screen recording of the transport, a host loop count if exposed, or a repeated arrangement with exactly 100 pulse pairs. Stop after crossing 100 and before crossing 101. Require a cue-count increase of exactly 100 in each host. Record the counting method. This tests host-to-mock cue delivery.

Save one reusable project per host as **PixLite-SHOWTime-DAW Mock Logic** and **PixLite-SHOWTime-DAW Mock Live**. Keep the audio media with each project so it opens on another Mac. Confirm each project reopens and names the intended plug-in format.

## 4. Wired bench qualification

Use a known PixLite on a wired test network with dedicated test pixels. Click **Find** and record the name, IPv4 address, and firmware. Record any local network permission prompt. Select the physical device, click **Connect**, and use **Sign in** if required. Confirm the visible SHOWTime media and compare the status and telemetry with the controller. [Apple local network privacy](https://developer.apple.com/documentation/technotes/tn3179-understanding-local-network-privacy)

Capture the unauthenticated version response from the known bench address using the `GET /ver` route. Substitute the bench IP in this command.

```bash
curl --noproxy '*' --fail --silent --show-error --max-time 5 \
  'http://BENCH_IP/ver' | tee evidence/bench-version.json
```

Record the exact firmware build and `apiVer` entries. If the v1 range excludes minor 10, expect a version warning and mark physical control blocked.

| ID | Action | Expected result |
| --- | --- | --- |
| P01 | Connect, choose **Cue only**, **Once** and a known visible scene. Wait before and after arming with transport stopped. Press **Play Now** once. Repeat with a playlist. Try **Loop** and **500 ms** fade. | Check repeat count and visible transition. Intensity stays unchanged. Connect and Arm leave the output alone. Each explicit trigger starts the selected file. |
| P02 | Select **Cue + intensity** and run the active-track Trigger and Intensity lanes. Try 25%, 75%, and a two-bar fade on the test pixels. Disarm, choose **Intensity only**, re-arm and repeat. | Trigger starts the cue once. Brightness follows the programmed master. In **Intensity only**, only brightness changes. Record any active live intensity source that takes precedence. |
| P03 | While armed, bypass or start an offline bounce. Then disconnect Ethernet before the next cue, restore the link, and inspect the original instance. | Offline processing produces no physical changes. A failed command disconnects and disarms. Reconnecting or re-arming never replays the missed cue. |
| P04 | Select two wired PixLites in two instances. Fire each and compare its output. Try arming both instances against the same MAC. | The controllers act independently. Only one instance can arm the same device in a host process. |
| P05 | On each host, measure the interval from DAW cue to visible LED onset over 100 section cues on the wired bench. | Provisional target is zero missed or duplicate cues and a 95th-percentile onset within 100 ms. Record measured values separately from the mock test. |
| P06 | On an isolated authorised rig only, test Colour with no card, starting at low intensity. Measure the first cut, a 1 s red to blue transition, a retarget, simultaneous brightness automation and disarm. Repeat with a playing scene and verify the return to that scene. | Record affected pixel and auxiliary DMX outputs, intermediate channel values, latency, end values, missed steps and visible stepping. Check that disarm holds the last look. Record actual firmware and API versions. |
| P07 | Compare the controller's preset slots with the editor. Check 8-bit and 16-bit presets and available RGB, RGBW and RGBWX configurations. Test W and X separately at low master intensity. | Slot order and channel values match. Record which white each emitter actually produces. Mark unavailable layouts untested. |
| P08 | Run a sustained colour curve. Use the controller to switch separately to a scene, playlist, Live, Blank and Freeze. Repeat during a manual fade. | The new look persists despite further lane movement. Intensity still works. A fresh Colour Active edge can restart colour. Record any race, controller response and visible timing. |

## 5. Return to James

Return the two test projects and an `evidence` folder with logs, one screenshot of the automation and status in each host, and any recordings that show a failure or the repeatability run. Include a short result table with one row per test and host. Use **Pass**, **Fail**, **Blocked**, or **Inconclusive**. For each failure, include the smallest reproduction, expected and actual results, the count before and after if relevant, and a screenshot or log excerpt. If the host UI is unavailable, mark the interactive tests as blocked. Remove identifying information before sharing results.

The macOS mock milestone passes when both arm64 bundles build, CTest and AU validation pass, both host formats load, the active-track checks pass, and each host completes the 100-cue run without a missed or duplicate cue. Report silent-track behavior and physical bench results separately. An inconclusive offline check remains an open qualification item.
