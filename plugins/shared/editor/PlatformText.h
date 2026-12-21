#pragma once

#include <string>
#include <vector>

namespace pixlite::i18n {
std::string systemTag();

// The native shaper supplies a white RGBA mask at twice the logical resolution.
// The editor tints it for the active theme.
struct GlyphRun {
  int width = 0, height = 0;
  std::vector<unsigned char> pixels;
};
GlyphRun shape(const std::string& utf8, const std::string& tag, int pixels, bool bold);
}
