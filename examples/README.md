# From a scene to solid colour and back

Use the built-in Stage left mock, choose **Cue + intensity**, select
**Intro.scn** and loop the file. Set the DAW to 120 BPM in 4/4. Add eight
bars of audio to keep the track active. Arm mock and play from the start.

[These points](scene-colour.csv) are an editable reference for Arrangement
automation in Live, track automation in Logic or automation curves in Waveform.
Enter them by hand. The CSV is not a host project or an import format.
Use steps for Trigger and Colour Active and straight lines for the other lanes.
Intensity is a percentage. RGB values use 0 to 255. Leave White and Extra at zero.

| Time in seconds | What to watch |
| --- | --- |
| 0 to 2 | Set the initial brightness. No colour or file starts. |
| 2 | A 100 ms Trigger pulse starts Intro.scn. |
| 4 to 7 | Colour Active rises. The scene gives way to a red wash that moves to blue. |
| 7 to 8 | The colour holds while intensity falls. |
| 8 | Another Trigger pulse restarts Intro.scn. |
| 8 to 16 | The file keeps playing under the brightness envelope. |

The mock should finish with two accepted cues. Starting playback in the middle
of the wash requires a new Off to On edge to take colour control. When checking
an actual controller, choose a known test file and an appropriate low level.
