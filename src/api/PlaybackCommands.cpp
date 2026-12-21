#include "Requests.h"
#include <algorithm>

namespace pixlite {
using namespace api;

static Json colourParams(const DevicePalette& palette, const Colour& colour) {
  Json values = Json::array();
  for (unsigned i = 0; i < palette.channels; ++i)
    values.push_back(palette.highResolution ? colour[i] : byteValue(colour[i]));
  return {{"op", "Color"}, {"color", values}, {"colorRes", palette.highResolution ? "16Bit" : "8Bit"},
          {"durMs", 0}, {"fadeMs", 0}};
}

CommandResult sendPhysicalCommand(const PhysicalSession& session, const std::string& cue,
    std::optional<unsigned> intensity, const StatisticsExchange& exchange,
    const std::function<bool()>& stillCurrent, Playback playback, std::optional<Colour> colour, bool continuingColour) {
  if (!stillCurrent()) return {};
  const bool play = !cue.empty();
  if (static_cast<int>(play) + intensity.has_value() + colour.has_value() != 1 ||
      (colour && (session.palette.channels < 3 || session.palette.channels > colour->size())) ||
      session.mac.empty() || (play && (!cueFilename(cue) ||
      std::find(session.cues.begin(), session.cues.end(), cue) == session.cues.end())) ||
      (intensity && *intensity > 255)) return {false, ControllerError::rejected};
  try {
    verifyIdentity(session, exchange);
    if (!stillCurrent()) return {};
    if (colour && continuingColour) {
      // status.params is the current mode. state.op can instead be a playlist item.
      const auto status = post(session, exchange, "statusRead", 6, {{"path", {"mode", "params"}}});
      const auto& live = status.at("status");
      if (live.value("mode", "") != "playback" || !live.contains("params") || !live.at("params").is_object() ||
          live.at("params").value("op", "") != "Color")
        return {false, ControllerError::none, true};
      if (!stillCurrent()) return {};
    }
    if (play || colour) {
      const Json params = colour
          ? colourParams(session.palette, *colour)
          : Json{{"op", "File"}, {"file", cue}, {"cnt", playback.once ? 1 : 0}, {"fadeMs", playback.fadeMs}};
      const auto played = post(session, exchange, "modePlayback", 2, params);
      if (!played.contains("status") || !played.at("status").is_object())
        return {false, ControllerError::invalidResponse};
      if (played.contains(Json::json_pointer("/status/state/err")))
        return {false, ControllerError::playbackError};
    } else {
      post(session, exchange, "progInt", 2, {{"item", Json::array({
          {{"out", "Pix"}, {"op", "Set"}, {"fc", *intensity}, {"durMs", 50}}
      })}}, true);
    }
    return {true, {}};
  } catch (const ApiFailure& failure) {
    return {false, failure.error};
  } catch (const std::exception&) {
    return {false, ControllerError::outcome};
  }
}

}
