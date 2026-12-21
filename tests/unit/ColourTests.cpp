#include "TestSupport.h"
#include "ChannelEdit.h"
#include "playback/CueEngine.h"
#include <nlohmann/json.hpp>

#include <chrono>
#include <string_view>

using namespace pixlite;
using namespace std::chrono_literals;

void colourTest() {
  using namespace pixlite::editor;
  require(channelEntry("0", 20) == 0 && channelEntry("255", 20) == 255, "Channel entry limits");
  for (auto invalid : {"", "-1", "2.4", "256", "10a", "1000", "020"})
    require(!channelEntry(invalid, 20), "Invalid or unchanged entry replaced a preset");
  ChannelDrag drag{100., 100.f};
  require(!drag.move(99, false) && !drag.moving, "Click jitter began a drag");
  require(drag.move(90, false) == 120./255 && drag.moving, "Drag direction or scaling");
  require(drag.move(94, true) == 119./255, "Fine adjustment");
  require(drag.move(300, false) == 0 && drag.move(-100, false) == 1, "Channel clamp");

  const auto start = ColourRamp::Clock::now();
  const Colour red{255,0,0}, blue{0,1,255}, black{};
  ColourRamp ramp{red, blue, start, 500};
  require(ramp.at(start - 1ms) == red && ramp.at(start) == red, "Wrong fade start");
  require(ramp.at(start + 250ms) == Colour{128,1,128}, "Wrong fade midpoint");
  require(ramp.at(start + 1000ms) == blue, "Late worker missed exact fade endpoint");
  ramp.durationMs = 0;
  require(ramp.at(start) == blue, "Cut was interpolated");

  Colour five{45, 502, 333, 65535, 11111};
  require(ColourRamp{black,five,start,500}.at(start+250ms) == Colour{23,251,167,32768,5556}, "W/X fade lost");
  Automation a;
  a.setArmed(true);
  a.observe({true,false,false,-192,64}, false, 55, five, true);
  a.observe({true,false,false,-128,64}, false, 55, five, true);
  require(!a.takeColour(a.writeStamp()), "Starting inside a colour region took over");
  a.observe({true,false,false,-64,64}, false, 55, five);
  a.observe({true,false,false,0,64}, false, 55, five, true);
  require(a.takeColour(a.writeStamp()) == five, "W/X automation lost");
  a.observe({true,false,false,64,64}, false, 55, red, true);
  a.observe({true,false,false,128,64}, false, 56, black, true);
  require(a.takeColour(a.writeStamp()) == black && !a.takeColour(a.writeStamp()), "RGB coalescing lost black");
  a.observe({true,false,false,192,64}, false, 56, blue, true);
  a.setArmed(false);
  a.setArmed(true);
  require(!a.takeColour(a.writeStamp()), "Rearm retained RGB");
  a.observe({true,false,false,192,64}, false, 56, blue);
  a.observe({true,false,false,256,64}, false, 56, blue, true);
  a.observe({false,false,false,320,64}, false, 56, blue);
  require(!a.takeColour(a.writeStamp()), "Stopped timeline kept RGB");

  CueEngine mock;
  mock.select(mock.status().devices.front());
  mock.setMode(OutputMode::colour);
  require(mock.arm() && !mock.status().canPlay, "Mock colour needs a cue");
  mock.applyColour(red, 10);
  for (int i = 0; i < 200 && !mock.status().acceptedColour; ++i) std::this_thread::sleep_for(5ms);
  require(mock.status().acceptedColour == red && mock.status().acceptedLevel == 10, "Mock colour failed");
  mock.applyColour(blue, 10);
  mock.automation.observe({false,false,true,0,64}, false, 55, black);
  mock.automation.observe({false,false,false,0,64}, false, 55, black);
  std::this_thread::sleep_for(120ms);
  require(mock.status().acceptedColour == red, "Bypass leaked a manual fade");
  mock.disarm();
  require(!mock.status().acceptedColour, "Disarm retained stale colour");
}
