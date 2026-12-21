#pragma once

#include <algorithm>
#include <cmath>
#include <optional>
#include <string_view>

namespace pixlite::editor {

// The editor uses whole bytes. A click or an unchanged edit must leave the
// original 16-bit preset value intact.
inline std::optional<unsigned> channelEntry(std::string_view text, unsigned initial) {
  if (text.empty() || text.size() > 3) return {};
  unsigned value = 0;
  for (char ch : text) {
    if (ch < '0' || ch > '9') return {};
    value = value * 10 + (ch - '0');
  }
  if (value > 255 || value == initial) return {};
  return value;
}

struct ChannelDrag {
  double position = 0;
  float lastY = 0;
  bool moving = false;

  std::optional<double> move(float y, bool fine) {
    const auto delta = lastY - y;
    if (!moving && std::abs(delta) < 3.f) return {};
    moving = true;
    lastY = y;
    position = std::clamp(position + delta * (fine ? 0.25 : 2.), 0., 255.);
    return std::round(position) / 255.;
  }
};

} // namespace pixlite::editor
