#include "TestSupport.h"
#include "playback/CueEngine.h"
#include <nlohmann/json.hpp>

#include <chrono>
#include <string_view>

using namespace pixlite;
using namespace std::chrono_literals;

void physicalControlTest() {
  using Json = nlohmann::json;
  const Device device{"ACDE48000080", "192.168.0.50", "Test fixture", {}};
  std::mutex lock;
  std::vector<Json> writes;
  std::atomic<bool> holdIdentity{false}, waiting{false}, loseReply{false};
  std::atomic<bool> noCard{false}, holdReply{false}, replying{false};
  Json config = Json::parse(R"({"pix":{"colorType":"RGB"},"operIf":{"pal":[],"colorRes":"8Bit"}})");
  std::atomic<int> external{0};
  auto fake = [&](const std::string& ip, bool secure, const std::string& target, const std::string& body) {
    require(ip == device.ip && !secure, "Physical request sent to wrong target");
    if (target == "/ver") {
      require(body.empty(), "Version probe has request data");
      return StatisticsHttpResponse{200,
        R"({"resp":"version","result":{"fwVer":"4.0.0","prodFamily":1349089331,"oem":0,"apiVer":[{"maj":"v1","min":[0,10]}],"operUser":{"en":true,"authReqd":false}}})"};
    }
    require(target == "/v1.10/?user=oper", "Physical request used wrong API or role");
    const auto request = Json::parse(body);
    const auto name = request.at("req").get<std::string>();
    Json response = {{"resp", name}, {"id", request.at("id")}};
    if (name == "constantRead") {
      if (holdIdentity.load()) {
        waiting.store(true);
        while (holdIdentity.load()) std::this_thread::sleep_for(1ms);
      }
      response["result"] = {{"constant", {{"dev", {{"macAddr", device.mac}}}}}};
    } else if (name == "statusRead") {
      if (request.at("id") == 6) {
        const char* ops[] = {"Color", "File", "Blank", "Freeze", "Live"};
        const int index = external.load();
        response["result"]["status"] = {{"mode", index == 4 ? "live" : "playback"},
            {"params", {{"op", ops[index]}}}, {"state", {{"op", "Color"}}}};
      } else response["result"] = {{"status", {{"status", "Normal"}, {"mode", "live"}}}};
    } else if (name == "configRead") {
      require(request.at("params").at("path") == Json::array({"pix.colorType","operIf.pal","operIf.colorRes"}),
              "Unexpected palette query");
      response["result"]["config"] = config;
    } else if (name == "fileList") {
      require(request.at("params").at("pattern") == Json::array({"*.scn", "*.pl"}), "Wrong SHOWTime file patterns");
      if (noCard) response["err"] = {{"code", 14}};
      else {
        response["result"] = Json::parse(
            R"({"files":[{"file":"Zebra.scn","attr":"v"},{"file":"Chorus.pl","attr":"v"},{"file":"Hidden.scn","attr":"h"},{"file":"../Outside.scn","attr":"v"}]})");
      }
    } else if (name == "statisticRead") {
      response["result"] = {{"statistic", {{"dev", {{"cpu", 12}}}}}};
    } else {
      require(name == "modePlayback" || name == "progInt", "Unexpected physical write");
      if (name == "progInt")
        require(body.find("\"op\":\"Set\"") < body.find("\"fc\":"),
                "Firmware 4.0.0 requires the operation before the intensity factor");
      std::lock_guard guard(lock);
      writes.push_back(request);
      if (holdReply) {
        replying = true;
        while (holdReply) std::this_thread::sleep_for(1ms);
      }
      if (loseReply.exchange(false)) return StatisticsHttpResponse{503, {}};
      if (name == "modePlayback") response["result"] = {{"status", {{"mode", "playback"}}}};
    }
    return StatisticsHttpResponse{200, response.dump()};
  };
  auto until = [](auto condition, const char* failure) {
    const auto deadline = std::chrono::steady_clock::now() + 2s;
    while (!condition() && std::chrono::steady_clock::now() < deadline)
      std::this_thread::sleep_for(5ms);
    require(condition(), failure);
  };
  auto totalWrites = [&] {
    std::lock_guard guard(lock);
    return writes.size();
  };

  {
    CueEngine clips(fake);
    Selection saved;
    saved.device = device;
    saved.cue = "Chorus.pl";
    saved.clipFiles = {"No longer on card.scn", "Zebra.scn"};
    clips.restore(saved);
    clips.connectPhysical();
    until([&] { return clips.status().physicalConnected; }, "Could not load clip bank");
    require(clips.arm(), "Could not arm clip bank");
    clips.automation.observe({true,false,false,0,64}, false, 20);
    clips.automation.observe({true,false,false,64,64}, false, 20, {}, false, 1);
    std::this_thread::sleep_for(80ms);
    require(totalWrites() == 0, "Missing scene recalled another file");
    clips.automation.observe({true,false,false,128,64}, false, 20, {}, false, 2);
    until([&] { return clips.status().acceptedFile == "Zebra.scn"; }, "Scene clip was not accepted");
    clips.disarm();
    std::lock_guard guard(lock);
    require(writes.size() == 1 && writes.front()["params"]["file"] == "Zebra.scn",
            "Scene clip did not follow the saved filename");
    writes.clear();
  }

  const auto rgb = config;
  for (const auto& layout : {std::string("RGB"), std::string("RGBW"), std::string("RGBWX")}) {
    for (bool high : {false, true}) {
      config["pix"]["colorType"] = layout;
      config["operIf"]["colorRes"] = high ? "16Bit" : "8Bit";
      auto row = high ? Json::array({0,1,65535,457,64536}) : Json::array({0,1,255,9,254});
      while (row.size() > layout.size()) row.erase(row.size() - 1);
      config["operIf"]["pal"] = Json(12, row);
      auto result = readStatistics(device, {}, fake, true);
      require(result.session && result.session->palette.count == 12, "Device palette missing");
      const auto& session = *result.session;
      require(session.palette.channels == layout.size(), "Wrong colour layout");
      const auto sent = sendPhysicalCommand(session, {}, {}, fake, [] {return true;}, {}, session.palette.values[11]);
      require(sent.accepted && writes.back()["params"]["color"] == row &&
              writes.back()["params"]["colorRes"] == config["operIf"]["colorRes"], "Lossy preset recall");
      writes.clear();
    }
  }
  for (const auto& bad : {Json::array({1,2,3}),Json::array({1,2,3,4,65536}),Json::array({1,2,3,4,-1}),
                          Json::array({1,2,3,4,0.5})}) {
    config["operIf"]["pal"][0] = bad;
    const auto result = readStatistics(device, {}, fake, true);
    require(result.session && !result.session->palette.count, "Invalid palette accepted");
  }
  config["pix"]["colorType"] = "unsupported";
  const auto unknown = readStatistics(device, {}, fake, true);
  require(unknown.session && !sendPhysicalCommand(*unknown.session, {}, {}, fake, [] {return true;}, {}, Colour{}).accepted
          && writes.empty(), "Unknown layout allowed colour");
  config = rgb;
  CueEngine engine(fake), duplicate(fake);
  engine.select(device);
  require(!engine.arm(), "Unconnected controller armed");
  engine.connectPhysical();
  until([&] { return engine.status().physicalConnected; }, "Physical connection failed");
  require(engine.selection().device.firmware == "4.0.0", "Firmware snapshot missing");
  require(!engine.status().canArm && !engine.arm(), "Empty cue implicitly enabled intensity");
  engine.setCue("Removed.scn");
  require(!engine.status().canArm && !engine.arm(), "Missing media armed");
  require(engine.status().cues == std::vector<std::string>{"Chorus.pl", "Zebra.scn"},
          "SHOWTime cue filtering failed");
  engine.setCue("Chorus.pl");
  engine.setMode(OutputMode::both);
  const auto summary = engine.status(false);
  require(summary.hasMedia && summary.canArm && summary.cues.empty() && summary.devices.empty(),
          "Status poll dropped availability or copied the media library");
  require(engine.arm(), "Connected device did not arm");
  duplicate.select(device);
  duplicate.setMode(OutputMode::intensity);
  duplicate.connectPhysical();
  until([&] { return duplicate.status().physicalConnected; }, "Duplicate test connection failed");
  require(!duplicate.arm(), "Two instances armed the same physical controller");
  require(totalWrites() == 0, "Connecting or arming sent a write");

  engine.playNow();
  until([&] { return totalWrites() == 1; }, "Play Now did not reach the device transport");
  engine.automation.observe({true, false, false, 0, 64}, false, 80);
  engine.automation.observe({true, false, false, 64, 64}, true, 80);
  until([&] { return totalWrites() == 3; }, "Timeline cue or intensity missed");
  {
    std::lock_guard guard(lock);
    const Json playback = {{"op", "File"}, {"file", "Chorus.pl"}, {"cnt", 0}, {"fadeMs", 0}};
    require(writes[0].at("params") == playback, "Wrong physical playback payload");
    const auto intensity = std::find_if(writes.begin() + 1, writes.end(), [](const auto& write) {
      return write.at("req") == "progInt";
    });
    require(intensity != writes.end() && intensity->at("params").at("item") ==
        Json::array({{{"out", "Pix"}, {"op", "Set"}, {"fc", 80}, {"durMs", 50}}}),
        "Wrong physical pixel intensity payload");
  }

  // A stop or bypass during the identity read must prevent the following mutation.
  holdIdentity.store(true);
  engine.playNow();
  until([&] { return waiting.load(); }, "Play Now did not enter identity verification");
  engine.automation.observe({false, true, false, 128, 64}, true, 80);
  holdIdentity.store(false);
  std::this_thread::sleep_for(80ms);
  require(totalWrites() == 3, "Offline transition did not cancel a pending cue");

  // Some hosts stop calling the plug-in when the transport is suspended.
  waiting.store(false);
  holdIdentity.store(true);
  engine.automation.observe({true, false, false, 192, 64}, false, 80);
  engine.automation.observe({true, false, false, 256, 64}, true, 80);
  until([&] { return waiting.load(); }, "Timeline trigger did not begin identity verification");
  std::this_thread::sleep_for(550ms);
  holdIdentity.store(false);
  std::this_thread::sleep_for(80ms);
  require(totalWrites() == 3, "Suspended transport sent stale automation");

  engine.automation.observe({false, false, false, 128, 64}, false, 80);
  loseReply.store(true);
  engine.playNow();
  until([&] { return !engine.status().armed && !engine.status().physicalConnected; }, "Failed write did not disarm");
  engine.playNow();
  std::this_thread::sleep_for(80ms);
  require(totalWrites() == 4 && !engine.arm(), "Failed cue was retried or stale session rearmed");

  duplicate.setMode(OutputMode::cue);
  duplicate.setCue("Zebra.scn");
  duplicate.setPlayback({true, 500});
  require(duplicate.arm(), "Cue-only arm failed");
  duplicate.automation.observe({true, false, false, 0, 64}, false, 255);
  duplicate.automation.observe({true, false, false, 64, 64}, true, 225);
  duplicate.automation.manualIntensity(12);
  until([&] { return duplicate.status().acceptedCues == 1; }, "No cue acknowledgement");
  std::this_thread::sleep_for(100ms);
  {
    std::lock_guard guard(lock);
    require(writes.size() == 5 && writes.back().at("params") ==
        Json{{"op","File"}, {"file","Zebra.scn"}, {"cnt",1}, {"fadeMs",500}},
        "Cue-only sent a level or ignored playback options");
  }
  duplicate.setMode(OutputMode::intensity);
  require(!duplicate.status().armed && duplicate.arm() && !duplicate.status().canPlay,
          "Mode change left playback active");
  duplicate.playNow();
  duplicate.automation.observe({true, false, false, 128, 64}, false, 42);
  duplicate.automation.observe({true, false, false, 192, 64}, true, 42);
  until([&] { return duplicate.status().acceptedLevel == 42; }, "Intensity-only failed");
  std::this_thread::sleep_for(100ms);
  require(totalWrites() == 6 && duplicate.status().acceptedCues == 0, "Intensity-only fired a cue");
  duplicate.setPlayback({false, 0});
  require(!duplicate.status().armed, "Playback change did not disarm");

  noCard = true;
  engine.setMode(OutputMode::colour);
  engine.connectPhysical();
  until([&] { return !engine.status().readingStatistics; }, "No-card connection stalled");
  require(engine.status().report.noCard && !engine.status().hasMedia && engine.arm() && !engine.status().canPlay, "Colour required a card");
  require(!duplicate.arm(), "Colour did not hold the controller lease");
  const Colour red = rgb8(255,0,0), blue = rgb8(0,0,255), green = rgb8(0,255,0);
  engine.playNow();
  engine.applyColour(red, 32);
  until([&] { return engine.status().acceptedColour == red; }, "First colour missing");
  {
    std::lock_guard guard(lock);
    require(writes.size() == 8 && writes[6]["req"] == "progInt" && writes[7]["req"] == "modePlayback" &&
            writes[7]["params"] == Json{{"op","Color"},{"color",Json::array({255,0,0})},{"colorRes","8Bit"},{"durMs",0},{"fadeMs",0}},
            "Wrong block colour payload or ordering");
  }
  engine.setColourFade(500);
  engine.applyColour(blue, 32);
  until([&] { return engine.status().acceptedColour != red; }, "Fade did not start");
  const auto mid = engine.status().acceptedColour;
  require(mid && (*mid)[0] && (*mid)[2] && !(*mid)[1], "Did not interpolate RGB");
  engine.setColourFade(250);
  engine.applyColour(green, 32);
  until([&] { return engine.status().acceptedColour == green; }, "Retarget failed");
  const auto count = totalWrites();
  {
    std::lock_guard guard(lock);
    for (size_t i = 8; i < count; ++i) {
      const auto params = writes[i]["params"];
      require(params["op"] == "Color" && params["fadeMs"] == 0 && params["color"] != Json::array({0,0,255}) &&
              params["color"] != writes[i-1]["params"]["color"], "Stale target, firmware fade or repeated RGB");
    }
  }
  engine.setColourFade(5000);
  engine.automation.observe({true,false,false,0,64}, false, 32, red);
  engine.automation.observe({true,false,false,64,64}, true, 32, red, true);
  until([&] { return engine.status().acceptedColour == red; }, "RGB automation missed");
  engine.applyColour(blue, 32);
  engine.automation.observe({true,false,false,128,64}, false, 32, blue, true);
  std::this_thread::sleep_for(120ms);
  require(engine.status().acceptedColour != blue, "Host echo overrode manual fade");
  engine.automation.observe({true,false,false,192,64}, true, 64, green, true);
  until([&] { return engine.status().acceptedColour == green && engine.status().acceptedLevel == 64; },
        "DAW did not take over both lanes");
  require(engine.status().acceptedCues == 0, "Colour fired a stored cue");
  engine.automation.observe({false,false,false,256,64}, false, 64, green);
  engine.setColourFade(0);
  waiting = false;
  holdIdentity = true;
  const auto before = totalWrites();
  engine.applyColour(blue, 64);
  until([&] { return waiting.load(); }, "Colour skipped verification");
  engine.applyColour(red, 64);
  holdIdentity = false;
  until([&] { return engine.status().acceptedColour == red; }, "Replacement colour lost");
  require(totalWrites() == before + 1, "Replaced colour escaped during verification");
  // The controller received blue before the user changed their mind.
  // Fade from that acknowledgement, even though the previous target was red.
  holdReply = true;
  engine.applyColour(blue, 64);
  until([&] { return replying.load(); }, "No in-flight colour");
  engine.setColourFade(500);
  engine.applyColour(green, 64);
  holdReply = false;
  until([&] { return engine.status().acceptedColour == green; }, "In-flight retarget stalled");
  {
    std::lock_guard guard(lock);
    const auto next = writes[before + 2]["params"]["color"];
    require(next[0] == 0 && next[1] > 0 && next[2] > 0, "Ignored in-flight acknowledgement");
  }
  // Ignore a playlist's current item even if the item itself is a solid colour.
  for (int i = 1; i <= 4; ++i) {
    external = i;
    const auto previous = totalWrites();
    engine.applyColour(blue, 64);
    until([&] {return !engine.status().acceptedColour;}, "External takeover did not cancel the fade");
    require(totalWrites() == previous && engine.status().armed, "Fade stole output or disarmed intensity");
    engine.automation.manualIntensity(64+i);
    until([&] {return engine.status().acceptedLevel == 64+i;}, "Intensity stopped on external takeover");
    external = 0;
    engine.applyColour(green,64);
    until([&] {return engine.status().acceptedColour == green && engine.status().acceptedLevel == 64;}, "Could not reapply after takeover");
  }
  const auto beforeFailure = totalWrites();
  engine.setColourFade(0);
  loseReply = true;
  engine.applyColour(blue, 64);
  until([&] { return !engine.status().armed; }, "Unknown colour outcome did not disarm");
  std::this_thread::sleep_for(100ms);
  require(!engine.status().physicalConnected && totalWrites() == beforeFailure + 1, "Colour retried after failure");

  noCard = false;
  engine.setMode(OutputMode::both);
  engine.setCue("Chorus.pl");
  engine.connectPhysical();
  until([&] { return !engine.status().readingStatistics; }, "Reconnect stalled");
  require(engine.arm(), "Could not arm mixed timeline");
  int sample = 0;
  auto tick = [&](bool trigger, bool gate, Colour value, unsigned intensity) {
    engine.automation.observe({true,false,false,double(sample),64},trigger,intensity,value,gate);
    sample += 64;
  };
  tick(false,false,red,10);
  until([&] {return engine.status().acceptedLevel == 10;}, "Missing initial level");
  require(!engine.status().acceptedColour, "Starting playback replaced the current look");
  tick(false,true,red,10);
  until([&] {return engine.status().acceptedColour == red;}, "Colour edge did not take over");
  external = 1;
  tick(false,true,green,11);
  until([&] {return !engine.status().acceptedColour && engine.status().acceptedLevel == 11;}, "Playlist ignored");
  external = 0;
  tick(false,true,blue,12);
  until([&] {return engine.status().acceptedLevel == 12;}, "Intensity did not follow playlist");
  require(!engine.status().acceptedColour, "Held colour reclaimed output");
  tick(false,false,blue,12);
  tick(false,true,blue,12);
  until([&] {return engine.status().acceptedColour == blue;}, "New edge did not reclaim colour");
  tick(true,true,green,13);
  until([&] {return engine.status().acceptedCues == 1 && engine.status().acceptedLevel == 13;}, "Cue did not win");
  tick(false,true,green,14);
  tick(false,false,red,14);
  tick(true,true,green,15);
  until([&] {return engine.status().acceptedCues == 2 && engine.status().acceptedLevel == 15;}, "Simultaneous cue lost");
  std::this_thread::sleep_for(120ms);
  require(!engine.status().acceptedColour && engine.status().armed, "Colour overrode a cue");
  engine.disarm();
}
