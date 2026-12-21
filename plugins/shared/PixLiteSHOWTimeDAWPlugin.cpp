#include "PixLiteSHOWTimeDAWPlugin.h"
#include "parameters/Parameters.h"
#include <utility>

using namespace iplug;
using pixlite::toLevel;

PixLiteSHOWTimeDAWPlugin::PixLiteSHOWTimeDAWPlugin(const InstanceInfo& info, const Config& config) : Plugin(info, config) {
  GetParam(trigger)->InitBool("Trigger", false);
  GetParam(intensity)->InitDouble("Intensity", 100., 0., 100., 0.1, "%");
  // Retain the original IDs and 0..255 project scale. Fractional values
  // allow a controller's 16-bit preset to survive a host round trip.
  constexpr double step = 1. / 257.;
  GetParam(red)->InitDouble("Red", 255, 0, 255, step);
  GetParam(green)->InitDouble("Green", 96, 0, 255, step);
  GetParam(blue)->InitDouble("Blue", 0, 0, 255, step);
  GetParam(white)->InitDouble("White", 0, 0, 255, step);
  GetParam(extra)->InitDouble("Extra", 0, 0, 255, step);
  GetParam(colourActive)->InitBool("Colour Active", false);
  MakeDefaultPreset("Default", 1);

#if IPLUG_EDITOR
  configureEditor();
#endif
}

pixlite::Colour PixLiteSHOWTimeDAWPlugin::currentColour() const {
  pixlite::Colour value{};
  for (int i = red; i <= extra; ++i)
    value[i - red] = static_cast<std::uint16_t>(std::lround(GetParam(i)->Value() * 257.));
  return value;
}

#if IPLUG_DSP
#if PLUG_DOES_MIDI_IN
void PixLiteSHOWTimeDAWPlugin::ProcessMidiMsg(const IMidiMsg& msg) {
  if (msg.StatusMsg() != IMidiMsg::kNoteOn || msg.Velocity() <= 0) return;
  const unsigned note = msg.NoteNumber();
  if (note >= pixlite::firstClipNote && note < pixlite::firstClipNote + pixlite::maxSceneClips)
    pendingClip_ = note - pixlite::firstClipNote + 1;
}
#endif
void PixLiteSHOWTimeDAWPlugin::ProcessBlock(sample** inputs, sample** outputs, int frames) {
  for (int channel = 0; channel < NOutChansConnected(); ++channel) {
    if (channel >= NInChansConnected()) std::fill_n(outputs[channel], frames, sample{0});
    else if (inputs[channel] != outputs[channel]) std::copy_n(inputs[channel], frames, outputs[channel]);
  }
  // A swatch updates several host parameters. Skip any block that straddles
  // that gesture rather than publishing a partially updated colour.
  const auto revision = swatchRevision_.load();
  const auto rgb = currentColour();
  const bool stable = !(revision & 1) && swatchRevision_.load() == revision;
  unsigned slot = 0;
#if PLUG_DOES_MIDI_IN
  slot = std::exchange(pendingClip_, 0u);
#endif
  engine_.automation.observe({GetTransportIsRunning(), GetRenderingOffline(), GetBypassed(),
      GetSamplePos(), frames}, GetParam(trigger)->Bool(), toLevel(GetParam(intensity)->Value()),
      stable ? std::optional<pixlite::Colour>{rgb} : std::nullopt, GetParam(colourActive)->Bool(), slot);
}

void PixLiteSHOWTimeDAWPlugin::OnReset() {
  InvalidateAutomation(GetRenderingOffline() || GetBypassed());
}

void PixLiteSHOWTimeDAWPlugin::OnActivate(bool active) {
  InvalidateAutomation(!active || GetRenderingOffline() || GetBypassed());
}

void PixLiteSHOWTimeDAWPlugin::OnParamChange(int parameter, EParamSource source, int) {
  if (parameter == intensity && source == kUI)
    engine_.automation.manualIntensity(toLevel(GetParam(intensity)->Value()));
}

#endif

void PixLiteSHOWTimeDAWPlugin::InvalidateAutomation(bool blockManual) {
  engine_.automation.invalidate(blockManual);
}
