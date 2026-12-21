#include "PixLiteSHOWTimeDAWPlugin.h"
#include "parameters/Parameters.h"
#include <iterator>
#include <utility>

using namespace iplug;
using pixlite::fadeTimes;

namespace {
// Host chunk schema, independent of the release version.
constexpr int stateVersion = 5;
}

bool PixLiteSHOWTimeDAWPlugin::SerializeState(IByteChunk& chunk) const {
  const auto selected = engine_.selection();
  const int version = selected.clipFiles.empty() ? 4 : stateVersion;
  chunk.Put(&version);
  const int mock = selected.device.mock ? 1 : 0;
  chunk.Put(&mock);
  chunk.PutStr(selected.device.mac.c_str());
  chunk.PutStr(selected.device.ip.c_str());
  chunk.PutStr(selected.device.name.c_str());
  chunk.PutStr(selected.device.firmware.c_str());
  chunk.PutStr(selected.cue.c_str());
  const int mode = static_cast<int>(selected.mode), once = selected.playback.once;
  chunk.Put(&mode);
  chunk.Put(&once);
  chunk.Put(&selected.playback.fadeMs);
  chunk.Put(&selected.colourFadeMs);
  if (!SerializeParams(chunk)) return false;
  if (version == 5) {
    const int count = static_cast<int>(selected.clipFiles.size());
    chunk.Put(&count);
    for (const auto& file : selected.clipFiles) chunk.PutStr(file.c_str());
  }
  return true;
}

int PixLiteSHOWTimeDAWPlugin::UnserializeState(const IByteChunk& chunk, int start) {
  engine_.disarm();
  int version = 0, mock = 0;
  int position = chunk.Get(&version, start);
  if (position < 0 || (version < 1 || version > stateVersion)) return -1;
  position = chunk.Get(&mock, position);
  if (position < 0 || (mock != 0 && mock != 1)) return -1;
  pixlite::Selection selected;
  for (auto* field : {&selected.device.mac, &selected.device.ip, &selected.device.name,
                     &selected.device.firmware, &selected.cue}) {
    WDL_String value;
    position = chunk.GetStr(value, position);
    if (position < 0 || value.GetLength() > 255) return -1;
    *field = value.Get();
  }
  selected.device.mock = mock != 0;
  if (version == 1) {
    if (!selected.cue.empty() || mock) selected.mode = pixlite::OutputMode::both;
    else if (!selected.device.ip.empty()) selected.mode = pixlite::OutputMode::intensity;
  } else {
    int mode, once;
    position = chunk.Get(&mode, position);
    if (position < 0 || mode < 0 || mode > static_cast<int>(version >= 3 ? pixlite::OutputMode::colour : pixlite::OutputMode::intensity)) return -1;
    position = chunk.Get(&once, position);
    if (position < 0 || (once != 0 && once != 1)) return -1;
    position = chunk.Get(&selected.playback.fadeMs, position);
    if (position < 0 || std::find(std::begin(fadeTimes), std::end(fadeTimes),
                                  selected.playback.fadeMs) == std::end(fadeTimes)) return -1;
    selected.mode = static_cast<pixlite::OutputMode>(mode);
    selected.playback.once = once != 0;
  }
  if (version >= 3) {
    position = chunk.Get(&selected.colourFadeMs, position);
    if (position < 0 || std::find(std::begin(fadeTimes), std::end(fadeTimes),
                                  selected.colourFadeMs) == std::end(fadeTimes)) return -1;
  }
  // v1/v2 stopped at Intensity and v3 at Blue. Never consume the next host chunk.
  IByteChunk params;
  for (int i = 0; i < parameterCount; ++i) {
    double value = GetParam(i)->GetDefault();
    if (version >= 4 || (version == 3 && i < white) || i < red) {
      position = chunk.Get(&value, position);
      if (position < 0 || !std::isfinite(value)) return -1;
    }
    params.Put(&value);
  }
  if (version == 5) {
    int count = 0;
    position = chunk.Get(&count, position);
    if (position < 0 || count < 1 || count > static_cast<int>(pixlite::maxSceneClips)) return -1;
    for (int i = 0; i < count; ++i) {
      WDL_String file;
      position = chunk.GetStr(file, position);
      if (position < 0 || !file.GetLength() || file.GetLength() > 255) return -1;
      selected.clipFiles.emplace_back(file.Get());
    }
  }
  if (UnserializeParams(params, 0) < 0) return -1;
  if (position >= 0) engine_.restore(std::move(selected));
  return position;
}
