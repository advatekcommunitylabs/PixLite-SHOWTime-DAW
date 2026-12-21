#include "../shared/PixLiteSHOWTimeDAWPlugin.h"

class PixLiteSHOWTimeDAW final : public PixLiteSHOWTimeDAWPlugin {
public:
  explicit PixLiteSHOWTimeDAW(const iplug::InstanceInfo& info);
};

#include "IPlug_include_in_plug_src.h"

PixLiteSHOWTimeDAW::PixLiteSHOWTimeDAW(const iplug::InstanceInfo& info)
    : PixLiteSHOWTimeDAWPlugin(info, iplug::MakeConfig(parameterCount, 1)) {}
