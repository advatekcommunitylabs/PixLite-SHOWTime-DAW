#include "TestSupport.h"
#include "playback/CueEngine.h"
#include "localisation/Localisation.h"
#include "localisation/EditorMessages.h"
#include <nlohmann/json.hpp>

#include <chrono>
#include <string_view>

using namespace pixlite;
using namespace std::chrono_literals;

void statisticsTest() {
  const Device pixlite{"ACDE48000080", "192.168.0.50", {}, {}};
  const std::array<std::string, 4> replies{
      R"({"resp":"version","result":{"prodFamily":1349089331,"oem":0,"apiVer":[{"maj":"v1","min":[8,11]}],"operUser":{"en":true,"authReqd":false}}})",
      R"({"resp":"constantRead","id":1,"result":{"constant":{"dev":{"macAddr":"acde48000080"}}}})",
      R"({"resp":"statusRead","id":2,"result":{"status":{"status":"Error","mode":"playback"}}})",
      R"({"resp":"statisticRead","id":3,"result":{"statistic":{"dev":{"temp":{"current":-2.5},"cpu":0,"bankVolt":[5125,0]}}}})"};
  const std::array<const char*, 4> requests{"", "constantRead", "statusRead", "statisticRead"};
  auto simulate = [&](const Device& device, const auto& responses, bool secured = false) {
    std::size_t count = 0;
    const auto reading = readStatistics(device, secured ? std::optional<std::string>("abc") : std::nullopt,
        [&](const auto& ip, bool tls, const auto& target, const auto& body) {
      require(ip == device.ip && tls == secured && count < requests.size(), "Unexpected transport");
      if (count == 0) require(target == "/ver" && body.empty(), "Version probe sent credentials or a body");
      else {
        const std::string expected = secured
            ? "/v1.10/?user=oper&auth=ungWv48Bz-pBQUDeXa4iI7ADYaOWF3qctBD_YfIAFa0" : "/v1.10/?user=oper";
        require(target == expected && body.find(requests[count]) != std::string::npos, "Incorrect request");
        if (count == 3) require(body.find("dev.temp.current") != std::string::npos &&
            body.find("dev.cpu") != std::string::npos && body.find("dev.bankVolt") != std::string::npos,
            "Statistics paths did not match the spec");
      }
      return StatisticsHttpResponse{200, responses[count++]};
    });
    return std::make_pair(reading, count);
  };
  auto [reading, calls] = simulate(pixlite, replies);
  require(calls == 4 && reading.mac == pixlite.mac && reading.report.health == Health::error && reading.report.mode == "playback",
          "Expected verified API v1.10 status");
  Status connected;
  connected.physicalConnected = true;
  connected.report = reading.report;
  require(i18n::snapshot(0, connected).find("-2.5") != std::string::npos &&
          i18n::snapshot(0, connected).find("CPU 0.0% | Bank 1 5.125 V | Bank 2 0.000 V") != std::string::npos,
          "Telemetry units or zero value changed");
  auto responses = replies;
  responses[0].replace(responses[0].find("[8,11]"), 6, "[8,9]");
  require(simulate(pixlite, responses).second == 1, "Unsupported API sent a versioned request");
  responses = replies;
  responses[0].replace(responses[0].find("false"), 5, "true");
  const auto auth = simulate(pixlite, responses);
  require(auth.second == 1 && auth.first.report.needsPassword, "Password-required device received plaintext calls");
  require(simulate(pixlite, responses, true).second == 4, "Secure operator read did not complete");
  auto mismatched = pixlite;
  mismatched.mac = "ACDE48000081";
  const auto changed = simulate(mismatched, replies);
  require(changed.second == 2 && changed.first.report.error == ControllerError::identity,
          "Statistics read from a different controller");
  for (auto error : {ControllerError::certificate, ControllerError::tooLarge}) {
    auto failure = readStatistics(pixlite, {}, [error](auto&&...) -> StatisticsHttpResponse {
      throw ApiFailure{error};
    });
    require(failure.report.error == error, "Transport error lost");
  }
  responses = replies;
  responses[3] = R"({"resp":"statisticRead","id":3,"result":{"statistic":{"dev":{"cpu":"missing"}}}})";
  connected.report = simulate(pixlite, responses).first.report;
  require(i18n::snapshot(0,connected).find(i18n::text(0,i18n::Key::noStats)) != std::string::npos,
          "Missing measurements were shown as zero");
  responses[3] = R"({"resp":"statisticRead","id":4,"result":{"statistic":{}}})";
  require(simulate(pixlite, responses).first.mac.empty(), "Mismatched response accepted");
}
