#pragma once

#include "IPlug_include_in_plug_hdr.h"
#include "playback/CueEngine.h"

class PixLiteSHOWTimeDAWPlugin : public iplug::Plugin {
public:
  PixLiteSHOWTimeDAWPlugin(const iplug::InstanceInfo& info, const iplug::Config& config);
  bool SerializeState(iplug::IByteChunk& chunk) const override;
  int UnserializeState(const iplug::IByteChunk& chunk, int start) override;
  void OnIdle() override;

#if IPLUG_DSP
#if PLUG_DOES_MIDI_IN
  void ProcessMidiMsg(const iplug::IMidiMsg& msg) override;
#endif
  void ProcessBlock(iplug::sample** inputs, iplug::sample** outputs, int frames) override;
  void OnReset() override;
  void OnActivate(bool active) override;
  void OnParamChange(int parameter, iplug::EParamSource source, int offset) override;
#endif

protected:
  enum Parameter { trigger, intensity, red, green, blue, white, extra, colourActive, parameterCount };
  void InvalidateAutomation(bool blockManual);

private:
#if IPLUG_EDITOR
  void configureEditor();
#endif
  pixlite::Colour currentColour() const;
  std::atomic<unsigned> swatchRevision_{0};
  pixlite::CueEngine engine_;
#if PLUG_DOES_MIDI_IN
  unsigned pendingClip_ = 0;
#endif
};
