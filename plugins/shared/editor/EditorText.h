#pragma once

#include "IGraphics.h"
#include "localisation/Localisation.h"
#include <list>
#include <string>

namespace pixlite {

inline constexpr char heading[] = "ShowtimeHeading";

// Each editor owns a cache for its own graphics context. Text is never
// shared between contexts, written to disk or processed on the audio thread.
class EditorText {
public:
  static bool nonAscii(std::string_view text);
  void draw(iplug::igraphics::IGraphics&, const iplug::igraphics::IText&,
            const iplug::igraphics::IRECT&, const std::string&, const i18n::Language&,
            bool rtl, bool userText);

private:
  struct Mask {
    std::string value, tag;
    int size, image, width, height;
    bool bold;
  };
  std::list<Mask> masks;
  bool native(iplug::igraphics::IGraphics&, const iplug::igraphics::IText&,
              const iplug::igraphics::IRECT&, const std::string&, const char* tag);
};

} // namespace pixlite
