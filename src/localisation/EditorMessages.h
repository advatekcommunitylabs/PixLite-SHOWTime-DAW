#pragma once

#include "playback/CueEngine.h"
#include "localisation/Localisation.h"

namespace pixlite::i18n {

std::string deviceLabel(int locale, const Device& device);
std::string snapshot(int locale, const Status& status);
std::string colourText(int locale, Key key, unsigned channels);
constexpr unsigned levelPercent(unsigned level) { return (level * 100 + 127) / 255; }
std::string outputMessage(int locale, const Status& status, bool manualAllowed);

} // namespace pixlite::i18n
