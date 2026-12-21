# PixLite Mk3 editor reference

[First cue](../FIRST_CUE.md) · [Project overview](../README.md)

## Using the editor

Create scenes in SHOWTime Studio and load them onto the controller. Connect
to see its scenes and playlists. The built-in mocks have their own sample files.
Open a dropdown and use the arrow keys and Enter to select, or Escape to cancel.
Long lists support the mouse wheel and page arrows.

Use the sun or moon in the header to switch between light and dark. Newly
opened editors remember the last choice on this computer. Other open editors
keep their existing appearance. The preference has no effect on automation,
arming or saved projects.

### Language

Open the globe next to the theme button. Choose **System language** or a
language by its native name. The globe shows the active language. **Beta**
means the translation is awaiting technical review. English is the source
language. The plug-in includes all 14 languages offline.

The preference is local to this user account. Open instances in the same
plug-in module update together. Reopen the editor in another host or format
to pick up the saved choice. The language is never part of a DAW project.

Automation names stay **Trigger**, **Intensity**, **Red**, **Green**,
**Blue**, **White**, **Extra** and **Colour Active** in every language. Device names, addresses and filenames stay as
entered. For technical reviews see [Localisation](../LOCALISATION.md).

## Place a scene on the timeline (VST3 preview)

Use a dedicated lighting track with live MIDI inputs off. In a host that
passes MIDI to audio effects, connect the controller and choose **Cue +
intensity**. With output disarmed, choose a scene or playlist and drag the
**MIDI** handle next to its name onto the same track. Move or duplicate
the clip to set the next cue. Draw brightness on **Intensity** separately.

Arm and play from just before the clip. The first note recalls the file.
The clip end does not stop it. Use **Once** or **Loop** for playback.
The editor shows the most recently accepted file while armed. **Play Now**
repeats that file. The original Trigger lane still recalls the selection
you made before arming.

Save the project after adding clips. Each instance assigns notes 36 to 99
in first-drag order and stores up to 64 exact filenames. A matching note
on any MIDI channel during playback can fire a cue. Keep one onset at a
time, leave the pitch unchanged and keep clips on their original track.
Switching controller clears the mappings. Missing files are skipped.
Older builds cannot read projects with clip mappings. The AU audio effect
retains its existing Trigger workflow.

## Choose what this track controls

| Mode | Trigger or Play Now | Intensity fader and DAW envelope |
| --- | --- | --- |
| Cue only (new instances) | Starts the selected file | Leaves brightness unchanged |
| Cue + intensity | Starts the selected file. Colour Active can switch to a wash | Controls programmed pixel intensity |
| Intensity only | Disabled, even with a saved cue | Controls programmed pixel intensity |
| Colour | Trigger ignored. Use Apply colour or Colour Active | Controls programmed pixel intensity independently of RGB |

Use one instance per controller. **Once** plays the file once. **Loop**
repeats it until the controller changes playback. **Fade in** sets the
transition on the controller, from **Cut** through **5 s**. It is independent
of the DAW intensity envelope. Disarm before changing setup.

In any mode with intensity control, starting the transport while armed sends the
current intensity, initially 100%. Set a safe starting value before playback.
Drag the fader or click the percentage to type a value. Acknowledgements show
commands accepted since arming. They cannot confirm visible light output.

### Colour mode

Connect or Refresh reads up to 12 device presets with `configRead`. The editor
shows the configured RGB, RGBW or RGBWX channels. W is **White** and X is
**Extra**. Match those to your fixture wiring for RGB+CCT. The preview treats
both as neutral. Hover a device preset for its original channel values. The
numeric controls use a 0 to 255 scale. Drag up or down on a number, hold
Shift for fine control or click to type. Full 16-bit precision is retained
for 16-bit presets. Mocks or an empty or invalid palette use local swatches.
An unknown physical layout prevents solid colour output. No settings are written.

With transport stopped, stage a colour and use **Apply colour**. The first
colour cuts in. Subsequent swatches fade from the last accepted colour using
the selected **Colour fade**. The worker sends `modePlayback` Color with no
firmware fade. Each of colour and intensity has a 20 Hz ceiling. Network
latency and controller load can reduce that rate.

### Switching between a file and solid colour

A controller plays one look at a time. Choose **Cue + intensity** for
[an example timeline](../examples/README.md) with both kinds of look.

1. Start **Colour Active** Off. A rising **Trigger** starts the selected file.
2. Set the channel values and switch **Colour Active** On. Keep it On through
   the colour region. Draw transitions directly in the channel lanes.
3. Switch **Colour Active** Off to stop sending colours. This holds the last
   look. Pulse **Trigger** to start the file again. A file cue wins simultaneous
   edges. A held On at startup, seek, loop or rearm cannot take over by itself.
4. Draw **Intensity** across the entire section. It operates independently.

Before continuing a fade or curve, the worker checks `status.mode` and
`status.params.op`. A scene, playlist, Live, Blank or Freeze interrupts the
colour stream, even when the current playlist item is a colour. A new Off
to On edge can take control again. There is no atomic reservation across
network clients. An external change between a check and its write can race
that write. The plug-in does not issue Live, Blank or Freeze itself.

## Try the mock

1. Insert **PixLite Mk3** as an audio effect on an active mono or stereo track.
2. Choose **Stage left (mock)**, **Cue + intensity**, and **Intro.scn**.
   Set **Once** and click **Arm mock**.
3. Click **Play Now** and watch the cue count. Drag **Intensity** to check the
   simulated output level. Add a second instance for **Stage right (mock)**.
4. Expose **Trigger** and **Intensity** in the DAW. For the first test use an
   arrangement automation lane in Live and track automation in Logic. Start
   with Trigger Off, draw an On step at the cue, leave it On for at least one
   audio processing block, then return it to Off. Draw a two-bar intensity fade.
5. Save and reopen. The device and cue should be selected and the instance
   disarmed. Starting or seeking while Trigger is already On takes that value
   as the baseline. Start before the cue with Trigger Off to fire it.

**Find** sends ADAR discovery only. Open the controller menu after the scan. The scan uses the OS default IPv4
route, then tries limited broadcast. Use **Enter IP** to stage an address on
another reachable subnet. The cue counter resets on disarm. The mock does not emulate optical fade timing.

## Control a physical PixLite

1. Select a physical PixLite and click **Connect**. The plug-in checks for
   API v1.10, verifies the MAC, and loads visible SHOWTime scenes and playlists
   from the controller's microSD root. It also shows a snapshot of controller
   health and available telemetry.
2. If required, click **Sign in** with the PixLite operator password. The
   authenticated session uses HTTPS on port 4443 with a trusted certificate
   that matches the selected IP. Credentials are held for the connection
   and are cleared when the target changes or the project reopens.
3. Choose the mode, file and playback options. Click **Arm output**.
   Use **Play Now** or automate a rising Trigger edge. Choose **Intensity only**
   to automate brightness without triggering media.
4. Move **Intensity** or automate it in the DAW. The plug-in sends the latest
   changed value up to 20 times per second using `progInt` with a 50 ms ramp.
   This adjusts the programmed pixel master. An active sACN or Art-Net
   intensity source can take precedence according to the controller's setup.

Use passwordless HTTP on a trusted local network. With password protection,
the default certificate may require a separately provisioned trusted
certificate matching the IP. The plug-in rejects certificate errors.

Disarming stops new commands and leaves the controller in its current state.
A failed write disconnects and disarms the instance. Reconnect and re-arm to
resume. A cue with an unknown outcome is never retried. Within a host process,
only one instance can arm a given physical controller. DAW projects remember
the controller, cue, mode, repeat, colour channels and separate scene and colour fades. They reopen disarmed and require
a new physical connection. Version 3 saves keep RGB and start with White, Extra and Colour Active off. Add a Colour Active edge to previous RGB envelopes. Version 2 saves retain their mode and playback options. Version 1 saves with a cue retain combined
control and looping with no fade. A version 1 IP selection with an empty cue
retains intensity-only control. Back up projects before resaving in the new format.

Firmware 4.0.0 is the bench target. The editor shows the firmware reported
by GET /ver and checks for advertised API v1.10 support. Status and telemetry
are snapshots. Disarm and click **Refresh** to check again.
