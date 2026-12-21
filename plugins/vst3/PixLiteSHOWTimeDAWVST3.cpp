#include "../shared/PixLiteSHOWTimeDAWPlugin.h"

class PixLiteSHOWTimeDAW final : public PixLiteSHOWTimeDAWPlugin {
public:
  explicit PixLiteSHOWTimeDAW(const iplug::InstanceInfo& info);
  Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data) override;
  void ProcessBlock(iplug::sample** inputs, iplug::sample** outputs, int frames) override;

private:
  bool nonRealtimeBlock_ = false;
};

#include "IPlug_include_in_plug_src.h"

PixLiteSHOWTimeDAW::PixLiteSHOWTimeDAW(const iplug::InstanceInfo& info)
    : PixLiteSHOWTimeDAWPlugin(info, iplug::MakeConfig(parameterCount, 1)) {}

Steinberg::tresult PLUGIN_API PixLiteSHOWTimeDAW::process(Steinberg::Vst::ProcessData& data) {
  nonRealtimeBlock_ = data.processMode != Steinberg::Vst::kRealtime;
  if (nonRealtimeBlock_ || GetBypassed()) InvalidateAutomation(true);
  const auto result = iplug::Plugin::process(data);
  if (GetBypassed()) InvalidateAutomation(true);
  return result;
}

void PixLiteSHOWTimeDAW::ProcessBlock(iplug::sample** inputs, iplug::sample** outputs, int frames) {
  // iPlug2 resets the offline flag from ProcessSetup before this callback.
  // VST3 can switch to prefetch per block without a new setupProcessing call.
  if (nonRealtimeBlock_) SetRenderingOffline(true);
  PixLiteSHOWTimeDAWPlugin::ProcessBlock(inputs, outputs, frames);
}
