#include "EditorText.h"
#include "PlatformText.h"
#include "nanovg.h"
#include <algorithm>

namespace pixlite {
using namespace iplug::igraphics;

bool EditorText::nonAscii(std::string_view text) {
  return std::any_of(text.begin(), text.end(), [](unsigned char c) { return c >= 128; });
}

bool EditorText::native(IGraphics& g, const IText& style, const IRECT& box,
                        const std::string& value, const char* tag) {
  auto* vg = static_cast<NVGcontext*>(g.GetDrawContext());
  const bool bold = std::string_view(style.mFont) == heading;
  const int size = static_cast<int>(style.mSize * 1.75f);
  auto it = std::find_if(masks.begin(), masks.end(), [&](const Mask& m) {
    return m.value == value && m.size == size && m.bold == bold && m.tag == tag;
  });
  if (it == masks.end()) {
    auto run = i18n::shape(value, tag, size, bold);
    if (run.pixels.empty()) return false;
    const int image = nvgCreateImageRGBA(vg, run.width, run.height, 0, run.pixels.data());
    if (!image) return false;
    masks.push_front({value, tag, size, image, run.width, run.height, bold});
    // Texture lifetime is scoped to the editor's NanoVG context.
    if (masks.size() > 96) {
      nvgDeleteImage(vg, masks.back().image);
      masks.pop_back();
    }
  } else masks.splice(masks.begin(), masks, it);
  const auto& m = masks.front();
  const float scale = std::min({.5f, box.W()/m.width, box.H()/m.height});
  const float w = m.width*scale, h = m.height*scale;
  const float x = style.mAlign == EAlign::Center ? box.MW()-w/2 :
                  style.mAlign == EAlign::Far ? box.R-w : box.L;
  const float y = box.MH()-h/2;
  const auto& c = style.mFGColor;
  auto fill = nvgImagePattern(vg, x,y,w,h,0,m.image,1.f);
  fill.innerColor = fill.outerColor = nvgRGBA(c.R,c.G,c.B,c.A);
  nvgSave(vg);
  nvgBeginPath(vg);
  nvgRect(vg,x,y,w,h);
  nvgFillPaint(vg,fill);
  nvgFill(vg);
  nvgRestore(vg);
  return true;
}
// Keep the complete filename in the menu and tooltip, even at the 63-byte limit.
void EditorText::draw(IGraphics& g, const IText& original, const IRECT& box,
                      const std::string& text, const i18n::Language& source,
                      bool rtl, bool userText) {
  if (text.empty()) return;
  auto style = original;
  if (rtl && style.mAlign != EAlign::Center)
    style.mAlign = style.mAlign == EAlign::Near ? EAlign::Far : EAlign::Near;
  // The source of a language name can differ from the editor language.
  // For external names, ask the OS for font fallback independently of the UI.
  if ((source.nativeText() || (userText && nonAscii(text))) &&
      native(g, style, box, text, source.tag)) return;
  IRECT measured;
  while (style.mSize > 12.f && g.MeasureText(style, text.c_str(), measured) > box.W())
    style.mSize -= 0.5f;
  if (g.MeasureText(style, text.c_str(), measured) <= box.W()) {
    g.DrawText(style, text.c_str(), box);
    return;
  }
  auto value = text;
  do {
    const auto last = value.find_last_not_of(" "); // also trim trailing spaces
    if (last == std::string::npos) { value.clear(); break; }
    auto pos = last;
    while (pos && (static_cast<unsigned char>(value[pos]) & 0xc0) == 0x80) --pos;
    value.resize(pos);
  } while (!value.empty() && g.MeasureText(style, (value + "...").c_str(), measured) > box.W());
  value += "...";
  g.DrawText(style, value.c_str(), box);
}

} // namespace pixlite
