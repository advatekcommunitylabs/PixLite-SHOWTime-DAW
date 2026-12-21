#pragma once

#include <algorithm>

namespace pixlite::editor {
// Query only on an output change, on the editor thread.
bool motionAllowed();

struct OutputMotion {
  static constexpr int durationMs = 260;
  float start = 0, target = 0;

  // A new transition may start midway through its predecessor.
  constexpr float position(float progress) const {
    const float t = std::clamp(progress, 0.f, 1.f);
    const float eased = t*t*(3.f-2.f*t);
    return start + (target-start)*eased;
  }
};
}
