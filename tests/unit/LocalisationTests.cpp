#include "TestSupport.h"
#include "playback/CueEngine.h"
#include "localisation/Localisation.h"
#include "localisation/EditorMessages.h"

#include <chrono>
#include <string_view>

using namespace pixlite;
using namespace std::chrono_literals;

void localisationTest() {
  namespace tr = pixlite::i18n;
  using tr::Key;
  constexpr const char* tags[] = {"en-US","es-ES","de-DE","fr-FR","it-IT","nl-NL","pl-PL",
                                  "pt-PT","ar","zh-CN","zh-TW","ja-JP","ko-KR","sv-SE"};
  static_assert(std::size(tags) == tr::languages.size());
  for (int i = 0; i < static_cast<int>(std::size(tags)); ++i) {
    require(tr::resolve(tags[i]) == i && tr::preference(tags[i]) == i, "Wrong language order or preference");
    require(tr::languages[i].beta == (i != 0), "Unexpected language review status");
    require(tr::languages[i].rtl() == (i == tr::preference("ar")), "Wrong reading direction");
    const std::string hint = tr::text(i,Key::rgbHint);
    for (auto label : {"Red", "Green", "Blue", "Intensity"})
      require(hint.find(label) != std::string::npos, "Translated host parameter name");
    require(std::string_view(tr::text(i,Key::cueReady)).find("Trigger") != std::string_view::npos,
            "Translated Trigger name");
    require(tr::text(i,Key::arm) != std::string_view(tr::text(i,Key::disarm)), "Ambiguous arm control");
    Status status;
    status.discovery = Discovery{12};
    require(tr::snapshot(i,status).find("12") != std::string::npos, "Controller count lost");
    status.discovery = Discovery{0, true};
    require(tr::snapshot(i,status).find(tr::text(i, Key::adar)) == 0, "ADAR failure misreported");
    status.selection.device.ip = "127.0.0.1";
    status.selection.device.name = "Bank 1";
    require(tr::deviceLabel(i, status.selection.device) == "Bank 1 (127.0.0.1)", "Device name changed");
    status.report = {ControllerError::identity, false, true};
    require(tr::snapshot(i,status) == std::string(tr::text(i,Key::identity)) + " | " +
            tr::text(i,Key::reconnect), "Identity error lost");
    status.physicalConnected = true;
    status.report = {};
    status.report.bankVolts[0] = 5.012;
    require(tr::snapshot(i,status).find(std::string(tr::text(i,Key::bank)) + " 1 5.012 V") !=
            std::string::npos, "Telemetry changed");
    status.armed = true;
    status.selection.mode = OutputMode::both;
    status.acceptedCues = 9;
    require(tr::outputMessage(i,status,true).find(tr::text(i,Key::noLevel)) != std::string::npos,
            "No level must remain distinct from an accepted zero");
    for (unsigned level : {0u, 23u, 26u, 252u, 255u}) {
      status.acceptedLevel = level;
      ++status.acceptedCues;
      const auto message = tr::outputMessage(i,status,true);
      require(message == std::string(tr::text(i,Key::cues)) + "   " + std::to_string(status.acceptedCues)
              + "   /   " + tr::text(i,Key::level) + "   " + std::to_string(tr::levelPercent(level))
              + "%   /   " + tr::text(i,Key::unlock), "Footer lost a label or live value");
    }
    status.selection.mode = OutputMode::colour;
    require(tr::outputMessage(i,status,true) == tr::text(i, Key::takeover), "Takeover warning missing");
    status.acceptedColour = Colour{65535, 0, 257, 2570, 25700};
    status.acceptedLevel = 255;
    for (unsigned channels = 3; channels <= 5; ++channels) {
      status.palette.channels = channels;
      const auto accepted = tr::outputMessage(i,status,true);
      const auto values = channels == 3 ? "255, 0, 1   /" :
                          channels == 4 ? "255, 0, 1, 10   /" : "255, 0, 1, 10, 100   /";
      require(accepted.find(values) != std::string::npos && accepted.find("100%") != std::string::npos,
              "Accepted channel order or intensity changed");
    }
    require(tr::outputMessage(i,status,false) == tr::text(i, Key::paused), "Blocked output misreported");
  }
  require(tr::resolve("zh-Hant-HK")==10 && tr::resolve("zh_HK")==10 && tr::resolve("zh-Hans-TW")==9 &&
          tr::resolve("pt-BR")==7 && tr::resolve("ar-EG")==8 && tr::resolve("fr-CA")==3 &&
          tr::resolve("EN-gb")==0 && tr::resolve("xx")==0 && tr::resolve("")==0, "System language fallback");
  require(tr::preference("system")==tr::systemChoice && tr::preference("unknown")==tr::systemChoice,
          "Invalid local preference");
}
