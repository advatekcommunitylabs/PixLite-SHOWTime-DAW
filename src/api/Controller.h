#pragma once

#include "discovery/Adar.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace pixlite {

struct StatisticsHttpResponse {
  unsigned status;
  std::string body;
};

using StatisticsExchange = std::function<StatisticsHttpResponse(
    const std::string& ip, bool secure, const std::string& target, const std::string& body)>;

// Full-scale linear channel values in API order. W and X have no fixed CCT.
using Colour = std::array<std::uint16_t, 5>;
constexpr Colour rgb8(unsigned r, unsigned g, unsigned b) {
  return {std::uint16_t(r * 257), std::uint16_t(g * 257), std::uint16_t(b * 257)};
}
constexpr unsigned byteValue(std::uint16_t v) { return (v + 128u) / 257u; }

struct DevicePalette {
  static constexpr int capacity = 12;
  unsigned channels = 0; // unknown, never guess a physical controller's layout
  bool highResolution = false;
  std::array<Colour, capacity> values{};
  int count = 0;

  Colour output(Colour value) const {
    for (unsigned i = 0; i < value.size(); ++i) {
      if (i >= channels) value[i] = 0;
      else if (!highResolution) value[i] = byteValue(value[i]) * 257;
    }
    return value;
  }
};

struct Playback {
  bool once = false;
  unsigned fadeMs = 0;
};

struct PhysicalSession {
  std::string ip;
  std::string mac;
  bool secure = false;
  std::string target;
  std::vector<std::string> cues;
  std::string firmware;
  DevicePalette palette;
};

// Controller results contain data only. No rendered text or session credentials
// cross the boundary between the network worker and the editor.
enum class ControllerError {
  none, unsupported, version, disabled, needPassword, denied, certificate, identity,
  connectionFailed, httpError, rejected, invalidResponse, playbackError, tooLarge, outcome
};

struct ApiFailure {
  ControllerError error;
  bool needsPassword = false;
  int code = 0;
};

enum class Health { unknown, normal, testing, error };

struct ControllerReport {
  ControllerError error = ControllerError::none;
  bool needsPassword = false;
  bool reconnect = false;
  Health health = Health::unknown;
  std::string mode;
  std::optional<double> temperatureC;
  std::optional<double> cpuPercent;
  std::array<std::optional<double>, 4> bankVolts{};
  std::size_t extraBanks = 0;
  bool noCard = false;
};

struct StatisticsReadout {
  ControllerReport report;
  std::string mac;
  std::optional<PhysicalSession> session;
};

StatisticsReadout readStatistics(const Device& device,
    const std::optional<std::string>& password,
    const StatisticsExchange& exchange, bool connectForControl = false);
struct CommandResult {
  bool accepted = false; // Cancelled before the mutation if false without an error.
  ControllerError error = ControllerError::none;
  bool superseded = false;
};

CommandResult sendPhysicalCommand(const PhysicalSession& session, const std::string& cue,
    std::optional<unsigned> intensity, const StatisticsExchange& exchange,
    const std::function<bool()>& stillCurrent, Playback playback = {},
    std::optional<Colour> colour = {}, bool continuingColour = false);
StatisticsHttpResponse statisticsHttp(const std::string& ip, bool secure,
    const std::string& target, const std::string& body);
std::string operatorPasswordHash(const std::string& password);

}
