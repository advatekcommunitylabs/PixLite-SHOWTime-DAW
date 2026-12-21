#include "localisation/Localisation.h"
#include "PlatformText.h"
#include "OutputMotion.h"

#include <iostream>

using pixlite::editor::OutputMotion;
constexpr OutputMotion arm{0,1}, disarm{1,0}, reverse{arm.position(.5f), 0};
static_assert(arm.position(-1) == 0 && arm.position(1) == 1);
static_assert(disarm.position(0) == 1 && disarm.position(2) == 0);
static_assert(reverse.position(0) == .5f && reverse.position(.5f) == .25f && reverse.position(1) == 0);

int main() {
  std::cout << "Output motion allowed: " << pixlite::editor::motionAllowed() << std::endl;
  namespace tr = pixlite::i18n;
  std::cout << "System language: " << tr::systemTag() << std::endl;
  int checked = 0;
  for (const auto& language : tr::languages) {
    if (!language.nativeText()) continue;
    const char* tag = language.tag;
    for (size_t i = 0; i < static_cast<size_t>(tr::Key::count); ++i) {
      auto value = tr::text(tr::preference(tag), static_cast<tr::Key>(i));
      for (const bool bold : {false, true}) {
        const auto run = tr::shape(value, tag, 28, bold);
        size_t ink = 0;
        for (size_t j = 3; j < run.pixels.size(); j += 4)
          if (run.pixels[j]) ++ink;
        if (!ink || run.width <= 0 || run.height <= 0 ||
            run.pixels.size() != static_cast<size_t>(run.width * run.height * 4) ||
            ink == run.pixels.size()/4) {
          std::cerr << "Invalid text mask for " << tag << " at index " << i << std::endl;
          return 1;
        }
        ++checked;
      }
    }
  }
  std::cout << "Rendered " << checked << " text masks. Native review still required." << std::endl;
}
