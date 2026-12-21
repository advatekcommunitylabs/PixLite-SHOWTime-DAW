#include "TestSupport.h"
#include "playback/CueEngine.h"
#include "localisation/Localisation.h"
#include "localisation/EditorMessages.h"

#include <chrono>
#include <string_view>

using namespace pixlite;
using namespace std::chrono_literals;

void engineTest() {
  CueEngine left, right;
  left.setMode(OutputMode::both);
  right.setMode(OutputMode::both);
  const auto options = left.status().devices;
  left.select(options[0]);
  left.setCue("Intro.scn");
  right.select(options[0]);
  right.setCue("Chorus.pl");
  require(left.arm() && !right.arm(), "Duplicate target writer");
  right.select(options[1]);
  right.setCue("Chorus.pl");
  require(right.arm(), "Second device failed to arm");
  left.automation.manualIntensity(17);
  left.playNow();
  right.automation.manualIntensity(205);
  const auto deadline = std::chrono::steady_clock::now() + 2s;
  auto isolated = [&] {
    const auto a = left.status(), b = right.status();
    return a.acceptedLevel == 17 && a.acceptedCues == 1 &&
           b.acceptedLevel == 205 && b.acceptedCues == 0;
  };
  while (!isolated() && std::chrono::steady_clock::now() < deadline)
    std::this_thread::sleep_for(10ms);
  require(isolated(), "Mock instances did not isolate cue and intensity");
  const auto saved = left.selection();
  left.restore(saved);
  require(!left.status().armed && left.selection().cue == "Intro.scn", "Restore re-armed");
  require(left.bindClip("Intro.scn") == firstClipNote, "First clip mapping");
  left.setCue("Chorus.pl");
  require(left.bindClip("Chorus.pl") == firstClipNote + 1, "Second clip mapping");
  left.setCue("Intro.scn");
  left.restore(left.selection());
  require(left.bindClip("Intro.scn") == firstClipNote && left.arm() &&
          !left.bindClip("Intro.scn"), "Mapping changed after restore or while armed");
  left.automation.observe({true,false,false,0,64}, false, 140);
  left.automation.observe({true,false,false,64,64}, false, 140, {}, false, 2);
  const auto until = std::chrono::steady_clock::now() + 2s;
  while (left.status().acceptedFile.empty() && std::chrono::steady_clock::now() < until)
    std::this_thread::sleep_for(5ms);
  require(left.status().acceptedFile == "Chorus.pl" && left.selection().cue == "Intro.scn",
          "Clip must recall the bound file without retargeting manual playback");
  left.select(options[1]);
  require(left.selection().clipFiles.empty(), "Clip mapping carried to another device");
  left.setCue("missing.scn");
  require(!left.arm() && i18n::outputMessage(0,left.status(),true) == i18n::text(0,i18n::Key::missing), "Missing cue armed");
  require(left.manualIp("192.168.0.51") && !left.arm() &&
          !left.status().physicalConnected, "Physical device armed");
}
