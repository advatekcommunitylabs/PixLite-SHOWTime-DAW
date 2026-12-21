# Your first four bars with PixLite Mk3

Give the bass a lighting cue. In this example the bass comes in at bar 2.
A pixel effect starts with it, grows brighter over two bars and settles back
down by the end of bar 4. Loop the phrase to rehearse it again.

This walkthrough assumes a **test build is installed**. It uses Ableton Live
12's Arrangement View. The plug-in is a Community Labs prototype. The Live
and Logic walkthroughs still need testing with the release builds.

## Read the output state

Look beside the language menu. The open circle means **Disarmed**.
The orange badge with a filled dot and underline means **Armed**. This instance can send commands, even
with the editor closed. A pause symbol and **Blocked** mean the host is
suppressing output. Check bypass and offline rendering before resuming.

**Disarm** stays where you armed the plug-in. It stops new commands from
this instance. It leaves the controller playing the current look.

## 1. Try a cue with just your laptop

1. Open a copy of a Live Set. Put a four-bar audio clip on an active audio
   track. Pick something with a clear change on the second bar.
2. In **Plug-ins**, search for **PixLite Mk3** and add the VST3 effect to
   that track. In Logic Pro, use the **Audio FX** slot and select the
   PixLite Mk3 Audio Unit under **Advatek Community Labs**.
3. Choose **Stage left (mock)**, then **Cue + intensity**. Pick **Intro.scn**
   under **Scene or playlist**, and choose **Once**.
4. Click the percentage beside **Pixel intensity**, type **20** and press
   Enter. Click **Arm mock**, then **Play Now** once.

Look for **Cues accepted 1**. The mock reports commands and brightness
without sending network traffic or showing an animation. Click **Disarm**
to reset the count before you try the timeline.

## 2. Put the cue in the music

In Live's Arrangement View, switch on **Automation Mode** above the track
headers. In the track's device chooser select **PixLite Mk3**, then select
**Trigger**. Use the extra automation lane button to keep that envelope
visible while you choose **Intensity**. In Logic, use track automation
in Read mode and choose the same two plug-in parameters.

Set the time signature to 4/4 in a practice Set, or use four bars of your
own arrangement. Draw a short step for Trigger and straight lines between
the Intensity points.

| Position | Trigger | Intensity | What happens |
| --- | --- | --- | --- |
| Bar 1, beat 1 | Off | 20% | Start here so the plug-in sees Off first. |
| Bar 2, beat 1 | On | 20% | The change to On starts the selected scene. |
| Bar 2, beat 2 | Off | Keep rising | The trigger is ready to fire again. The scene keeps playing. |
| Bar 4, beat 1 | Off | 60% | Brightest point of the phrase. |
| Bar 5, beat 1 | Off | 20% | End of the four-bar loop. |

Set Live's loop brace from the start of bar 1 to the start of bar 5 and
enable Arrangement Loop. Click **Arm mock**. Start playback in Live at
bar 1. Check for one accepted cue on the first pass and two on the second.
Watch the level rise and fall. Stop and disarm.

**Two different loops.** Live's loop repeats the music and automation.
The plug-in's **Loop** setting repeats a file on the controller. Leave it
on **Once** for this exercise. Starting halfway through a scene does not
locate the controller to that point. To repeat a cue, include the Off
section before the On step in your loop.

See Ableton's illustrated instructions for [automation lanes](https://www.ableton.com/en/live-manual/12/automation-and-editing-envelopes/)
and [looping the Arrangement](https://www.ableton.com/en/live-manual/12/arrangement-view/).

## Try a colour without a scene

For a simple wash behind the band, try a red verse and a blue chorus.
Start with the transport stopped and **Stage left (mock)** disarmed.

1. Choose **Colour**, set **Pixel intensity** to 20% and click the red
   swatch. Check the preview strip. Click **Arm mock**, then **Apply colour**.
   Look for **Accepted RGB 255, 0, 0**. The first colour cuts in.
2. Choose **1 s** under **Colour fade**, then tap the blue swatch.
   Watch the accepted values move towards **0, 64, 255**. Tap another
   swatch halfway through to change direction. For a custom target,
   drag up or down on a channel value. Hold **Shift** for fine adjustment.
   Click a number to type 0 to 255. Press Enter to accept or Esc to cancel.
   Click **Apply colour** when ready.
3. To time the transition, leave **Colour Active** Off for one beat, then
   turn it On. Draw **Red** from 255 to 0 and **Blue** from 0 to 255 over
   two bars. Hold **Green** at 0. Add an **Intensity** curve if you want
   the wash to build. The lanes set the timing. Trigger is ignored in Colour.
4. For a scene and wash in the same song, disarm and choose **Cue + intensity**.
   Select the file. [Use this example](examples/README.md) to alternate the
   file and solid colour while brightness continues across both.

**On a controller**, choose **Connect** then **Colour**. Look for **Device
presets** above the dots. Click a preset to load all its channels at once.
Hover over a dot to see the slot and its values above the intensity fader. After editing
presets on the PixLite, disarm and choose **Refresh**. If you see **Swatches**,
the editor is showing its built-in colours. Check W and X against
the fixture setup before raising intensity. Applying colour replaces the
playing look. Switching the lane Off or disarming leaves the last look on
the controller. Trigger the next scene explicitly.

If a preset snaps back, the DAW may be reading existing channel automation.
Stage it on a track without those envelopes or use the host's automation
write mode to record your choice. Check the lane values before arming.

## 3. Put the look behind you

For this part you need a compatible PixLite Mk3 on your computer's network,
a configured and powered pixel setup and an industrial microSD card for
SHOWTime media. The prototype checks for API v1.10. Firmware 4.0.0 is the
bench target. Use a rehearsal rig before taking the setup on stage.

1. **Make one look.** In the free browser-based [SHOWTime Studio](https://www.advateklighting.com/en-us/tools/showtime-studio),
   map your pixels and preview a slow colour chase. Render a scene file
   (`.scn`). For this example at 120 BPM, six seconds covers bars 2, 3 and 4.
2. **Check it on the controller.** Load the scene onto the controller's
   microSD card. Use the controller's [SHOWTime interface](https://www.advateklighting.com/en-us/software/showtime)
   to test playback or arrange several scenes into a playlist. Check
   the starting brightness on the rig. You can now close Studio.
3. **Choose the controller.** With the plug-in disarmed, click **Find**,
   open **Controller**, choose your PixLite and click **Connect**.
   Use **Enter IP** if you know its address. If prompted, use **Sign in**.
   See the [connection notes](docs/EDITOR.md#control-a-physical-pixlite) for protected controllers.
4. **Swap the mock cue for your scene.** Select the real file, **Cue + intensity**
   and **Once**. Check the starting level and the whole envelope before
   arming. New instances start at 100%. Use a level appropriate for your rig.
5. **Run the phrase.** With the transport stopped at bar 1, click **Arm output**.
   Start the arrangement. Check the physical lights as well as the cue count.
   An accepted command alone cannot tell you what the audience saw.

**End the rehearsal deliberately.** Stop the transport and disarm the plug-in.
This stops new commands. A scene can keep playing and the last brightness can
remain in effect. Use the controller's playback controls to end the scene.
Save your Set. Reconnect and arm when you reopen it.

## When the result is different

| What you see | What to check |
| --- | --- |
| No cues listed | Check for **No microSD card** or **No SHOWTime cues**. Make sure the file is visible in the card's root, then disarm and click **Refresh**. |
| Nothing fires on the second pass | Start the loop with Trigger Off. Check that the track is active and automation is being read. In Live, look for **Re-Enable Automation** after a manual change. |
| Brightness returns to an earlier value | Check the envelope at the playhead. To adjust it by hand, first check which automation is active. |
| The effect starts but brightness stays fixed | Select **Cue + intensity** and check whether another lighting source has priority over pixel intensity. **Cue only** leaves brightness alone. |
| You want the lights to change colour | Choose **Colour** for a solid wash. For colours that move across individual pixels, design the animation in SHOWTime Studio. |
| Fast steps merge | Use a longer fade. Put rapid animation into the scene on the controller. The plug-in sends the latest brightness value and can skip intermediate steps. |
| A second PixLite needs a different look | Add another instance and select the other controller. Only one instance in the host can arm the same physical controller at a time. |

[Back to the project](README.md)
