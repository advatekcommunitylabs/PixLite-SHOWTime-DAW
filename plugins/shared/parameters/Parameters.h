#pragma once

#include <algorithm>
#include <cmath>

namespace pixlite {
inline constexpr unsigned fadeTimes[] = {0, 100, 250, 500, 1000, 2000, 5000};

inline unsigned toLevel(double value) {
  if (!std::isfinite(value)) return 0;
  return static_cast<unsigned>(std::lround(std::clamp(value, 0., 100.) * 255. / 100.));
}

} // namespace pixlite
