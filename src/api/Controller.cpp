#include "Requests.h"
#include <algorithm>
#include <cmath>

namespace pixlite {
using namespace api;

namespace {
bool supports110(const Json& version) {
  const auto& versions = version.at("apiVer");
  if (!versions.is_array()) return false;
  for (const auto& item : versions) {
    if (!item.is_object() || item.value("maj", "") != "v1") continue;
    const auto& range = item.at("min");
    if (range.is_array() && range.size() == 2 && range[0].is_number_integer() &&
        range[1].is_number_integer() && range[0] >= 0 && range[0] <= 10 && range[1] >= 10)
      return true;
  }
  return false;
}

DevicePalette readPalette(const Json& config) {
  const auto& type = config.at("pix").at("colorType");
  DevicePalette palette;
  if (type == "RGB") palette.channels = 3;
  else if (type == "RGBW") palette.channels = 4;
  else if (type == "RGBWX") palette.channels = 5;
  else return {};

  // The palette is optional. Reject malformed rows without shifting slot numbers.
  if (!config.contains("operIf")) return palette;
  const auto& op = config.at("operIf");
  if (!op.contains("colorRes") || !op.contains("pal")) return palette;
  palette.highResolution = op.at("colorRes") == "16Bit";
  if (!palette.highResolution && op.at("colorRes") != "8Bit") return palette;
  const auto& rows = op.at("pal");
  if (!rows.is_array() || rows.size() > DevicePalette::capacity) return palette;
  const unsigned max = palette.highResolution ? 65535 : 255;
  for (size_t i = 0; i < rows.size(); ++i) {
    const auto& row = rows[i];
    if (!row.is_array() || row.size() != palette.channels) return palette;
    for (size_t ch = 0; ch < row.size(); ++ch) {
      const auto& v = row[ch];
      if (!v.is_number_integer() || v < 0 || v > max) return palette;
      palette.values[i][ch] = v.get<unsigned>() * (palette.highResolution ? 1 : 257);
    }
  }
  palette.count = static_cast<int>(rows.size());
  return palette;
}

void readTelemetry(const Json& data, ControllerReport& report) {
  auto read = [&](const char* path) -> std::optional<double> {
    const auto pointer = Json::json_pointer(path);
    if (!data.contains(pointer)) return {};
    const auto& field = data.at(pointer);
    if (!field.is_number()) return {};
    const auto value = field.get<double>();
    if (!std::isfinite(value)) return {};
    return value;
  };
  report.temperatureC = read("/dev/temp/current");
  if (const auto cpu = read("/dev/cpu"); cpu && *cpu >= 0 && *cpu <= 100)
    report.cpuPercent = cpu;
  const auto voltage = Json::json_pointer("/dev/bankVolt");
  if (data.contains(voltage) && data.at(voltage).is_array()) {
    const auto& banks = data.at(voltage);
    const size_t shown = std::min(banks.size(), report.bankVolts.size());
    for (size_t index = 0; index < shown; ++index) {
      if (banks[index].is_number_integer() && banks[index] >= 0)
        report.bankVolts[index] = banks[index].get<double>() / 1000.;
    }
    report.extraBanks = banks.size() - shown;
  }
}

}

StatisticsReadout readStatistics(const Device& device,
    const std::optional<std::string>& password, const StatisticsExchange& exchange,
    bool connectForControl) {
  if (device.mock || !validIPv4(device.ip)) return {{ControllerError::unsupported}};
  try {
    const bool secure = password.has_value();
    const auto version = result(exchange(device.ip, secure, "/ver", {}), "version");
    if (version.at("prodFamily") != 0x50697833 || version.at("oem") != 0)
      throw ApiFailure{ControllerError::unsupported};
    if (!supports110(version)) throw ApiFailure{ControllerError::version};
    const auto& oper = version.at("operUser");
    if (oper.at("en") != true) throw ApiFailure{ControllerError::disabled};
    if (!oper.at("authReqd").is_boolean()) throw ApiFailure{ControllerError::invalidResponse};
    if (oper.at("authReqd") == true && (!password || password->empty()))
      throw ApiFailure{ControllerError::needPassword, true};

    // Password-derived auth travels only over verified HTTPS. No redirects or retries.
    PhysicalSession session{device.ip, device.mac, secure, "/v1.10/?user=oper", {}};
    session.firmware = version.value("fwVer", "");
    if (secure && oper.at("authReqd") == true)
      session.target += "&auth=" + operatorPasswordHash(*password);
    session.mac = verifyIdentity(session, exchange);

    const auto status = post(session, exchange, "statusRead", 2, {{"path", {"status", "mode"}}});
    const auto& live = status.at("status");
    const auto health = live.value("status", "");
    const auto mode = live.value("mode", "");
    ControllerReport report;
    if (health == "Normal") report.health = Health::normal;
    else if (health == "Testing") report.health = Health::testing;
    else if (health == "Error") report.health = Health::error;
    if (mode == "live" || mode == "playback" || mode == "record" || mode == "testData")
      report.mode = mode;
    try {
      const auto stats = post(session, exchange, "statisticRead", 3,
                              {{"path", {"dev.temp.current", "dev.cpu", "dev.bankVolt"}}});
      const auto& telemetry = stats.at("statistic");
      if (!telemetry.is_object()) throw ApiFailure{ControllerError::invalidResponse};
      readTelemetry(telemetry, report);
    } catch (const ApiFailure& failure) {
      if (!connectForControl || failure.code == 0) throw;
      // Optional measurements may be unavailable on this controller.
    }
    if (!connectForControl) return {report, session.mac};

    try {
      const auto listing = post(session, exchange, "fileList", 4, {{"pattern", {"*.scn", "*.pl"}}});
      const auto& files = listing.at("files");
      if (!files.is_array()) throw ApiFailure{ControllerError::invalidResponse};
      for (const auto& entry : files) {
        const auto filename = entry.value("file", "");
        if (entry.value("attr", "") == "v" && cueFilename(filename))
          session.cues.push_back(filename);
      }
      std::sort(session.cues.begin(), session.cues.end());
      session.cues.erase(std::unique(session.cues.begin(), session.cues.end()), session.cues.end());
    } catch (const ApiFailure& failure) {
      if (failure.code != 14) throw;
      report.noCard = true;
    }
    try {
      const auto config = post(session, exchange, "configRead", 5,
          {{"path", {"pix.colorType", "operIf.pal", "operIf.colorRes"}}});
      session.palette = readPalette(config.at("config"));
    } catch (const ApiFailure& failure) {
      if (failure.code == 0) throw;
      // Restricted configuration access must not prevent file or intensity control.
    } catch (const Json::exception&) {
      // Unknown layout disables physical colour output.
    }
    const auto mac = session.mac;
    return {std::move(report), mac, std::move(session)};
  } catch (const ApiFailure& failure) {
    return {{failure.error, failure.needsPassword || password.has_value()}};
  } catch (const Json::exception&) {
    return {{ControllerError::invalidResponse}};
  } catch (const std::exception&) {
    // Do not expose transport or credential-bearing exception details.
    return {{ControllerError::connectionFailed, password.has_value()}};
  }
}

} // namespace pixlite
