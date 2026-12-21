#include "localisation/EditorMessages.h"
#include "localisation/Localisation.h"

#include <iomanip>
#include <locale>
#include <sstream>

namespace pixlite::i18n {
namespace {

Key diagnostic(ControllerError error) {
  switch (error) {
    case ControllerError::none: return Key::load;
    case ControllerError::unsupported: return Key::unsupported;
    case ControllerError::version: return Key::version;
    case ControllerError::disabled: return Key::disabled;
    case ControllerError::needPassword: return Key::needPassword;
    case ControllerError::denied: return Key::denied;
    case ControllerError::certificate: return Key::certificate;
    case ControllerError::identity: return Key::identity;
    case ControllerError::connectionFailed: return Key::connectionFailed;
    case ControllerError::httpError: return Key::httpError;
    case ControllerError::rejected: return Key::rejected;
    case ControllerError::invalidResponse: return Key::invalidResponse;
    case ControllerError::playbackError: return Key::playbackError;
    case ControllerError::tooLarge: return Key::tooLarge;
    case ControllerError::outcome: return Key::outcome;
  }
  return Key::error;
}

Key healthLabel(Health health) {
  switch (health) {
    case Health::normal: return Key::normal;
    case Health::testing: return Key::testing;
    case Health::error: return Key::error;
    case Health::unknown: return Key::unknown;
  }
  return Key::unknown;
}

std::string telemetry(int locale, const ControllerReport& report) {
  std::ostringstream line;
  line.imbue(std::locale::classic());
  line << std::fixed << std::setprecision(1);
  auto separator = [&]() { return line.tellp() > 0 ? " | " : ""; };
  if (report.temperatureC) line << *report.temperatureC << u8" °C";
  if (report.cpuPercent) line << separator() << "CPU " << *report.cpuPercent << "%";
  line << std::setprecision(3);
  for (size_t i = 0; i < report.bankVolts.size(); ++i) {
    if (report.bankVolts[i])
      line << separator() << text(locale, Key::bank) << " " << i+1 << " " << *report.bankVolts[i] << " V";
  }
  if (report.extraBanks) line << separator() << "+" << report.extraBanks;
  return line.tellp() > 0 ? line.str() : text(locale, Key::noStats);
}

std::string percent(unsigned level) {
  return std::to_string(levelPercent(level)) + "%";
}
} // namespace

std::string deviceLabel(int locale, const Device& device) {
  switch (mockIndex(device)) {
    case 0: return text(locale, Key::left);
    case 1: return text(locale, Key::right);
    default: return device.label();
  }
}

std::string snapshot(int locale, const Status& status) {
  const auto t = [locale](Key key) { return text(locale, key); };
  const auto& report = status.report;
  if (status.scanning) return t(Key::finding);
  if (status.readingStatistics) return t(Key::connecting);
  if (status.physicalConnected)
    return std::string(t(Key::lastCheck)) + "   /   " + t(healthLabel(report.health)) + "   /   " +
           telemetry(locale, report);
  const auto& device = status.selection.device;
  if (device.mock || device.ip.empty()) {
    if (!status.discovery || status.armed) return t(device.mock ? Key::noNetwork : Key::scan);
    const auto& scan = *status.discovery;
    const std::string summary = scan.unavailable ? t(Key::adar) :
        std::string(t(Key::found)) + "  " + std::to_string(scan.count);
    return summary + "   /   " + t(Key::choose);
  }
  std::string result = t(diagnostic(report.error));
  if (report.reconnect) result += std::string(" | ") + t(Key::reconnect);
  return result;
}

std::string colourText(int locale, Key key, unsigned channels) {
  std::string label = text(locale, key);
  const auto pos = label.find("RGB");
  if (pos != std::string::npos) label.replace(pos, 3, std::string_view("RGBWX").substr(0, channels));
  return label;
}

std::string outputMessage(int locale, const Status& s, bool manualAllowed) {
  const auto t = [locale](Key key) { return text(locale, key); };
  const auto& sel = s.selection;
  const bool cue = playsFiles(sel.mode);
  if (s.scanning || s.readingStatistics) return snapshot(locale, s);
  if (!s.armed) {
    if (!sel.device.mock && sel.device.ip.empty()) return t(Key::tryMock);
    if (!sel.device.mock && !s.physicalConnected)
      return t(s.report.needsPassword ? Key::needPassword : Key::load);
    if (s.targetBusy) return t(Key::busy);
    if (sel.mode == OutputMode::colour) return t(s.palette.channels ? Key::takeover : Key::unknownLayout);
    if (!s.canArm && !sel.cue.empty()) return t(Key::missing);
    if (!s.canArm) return t(s.hasMedia ? Key::needCue : Key::noMedia);
    return t(cue ? Key::cueReady : Key::levelReady);
  }
  if (!manualAllowed) return t(Key::paused);
  if (sel.mode == OutputMode::colour) {
    if (!s.acceptedColour) return t(Key::takeover);
    const auto& rgb = *s.acceptedColour;
    auto result = colourText(locale, Key::acceptedRGB, s.palette.channels) + "   ";
    for (unsigned i = 0; i < s.palette.channels; ++i)
      result += (i ? ", " : "") + std::to_string(byteValue(rgb[i]));
    return result + "   /   " + percent(s.acceptedLevel.value_or(0)) + "   /   " + colourText(locale, Key::tap, s.palette.channels);
  }
  std::string message;
  if (cue) message = std::string(t(Key::cues)) + "   " + std::to_string(s.acceptedCues);
  if (sel.mode == OutputMode::both && s.acceptedColour) message += "   /   " + std::string(t(Key::colour));
  if (sel.mode != OutputMode::cue) {
    if (cue) message += "   /   ";
    message += s.acceptedLevel ? std::string(t(Key::level)) + "   " + percent(*s.acceptedLevel) : t(Key::noLevel);
  }
  return message + "   /   " + t(Key::unlock);
}

} // namespace pixlite::i18n
