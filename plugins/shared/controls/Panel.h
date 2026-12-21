#pragma once

#include "PixLiteSHOWTimeDAWPlugin.h"
#include "localisation/Localisation.h"
#include "PlatformText.h"
#include "OutputMotion.h"
#include "EditorText.h"
#include "IControls.h"
#include "IPlugPaths.h"
#include <filesystem>
#include <fstream>

#include <algorithm>
#include <atomic>
#include <optional>
#include <cmath>
#include <cstdio>
#include <iterator>

namespace pixlite::editor {
using namespace iplug;
using namespace iplug::igraphics;

inline constexpr char font[] = "ShowtimeRegular";
using pixlite::heading;

using pixlite::OutputMode;
namespace i18n = pixlite::i18n;
using i18n::Key;
enum ControlTag { deviceTag, scanTag, addressTag, connectTag, cueTag, repeatTag, fadeTag,
                  cueModeTag, bothModeTag, levelModeTag, armTag, playTag, levelTag,
                  connectionTag, snapshotTag, messageTag, hintTag, stateTag, panelTag, themeTag, menuTag,
                  colourModeTag, redTag, greenTag, blueTag, whiteTag, extraTag, languageTag, clipTag, swatchTag };
struct SwatchValue { Key name; pixlite::Colour value; };
inline constexpr SwatchValue swatches[] = {
  {Key::red, rgb8(255,0,0)}, {Key::amber, rgb8(255,96,0)}, {Key::yellow, rgb8(255,220,0)}, {Key::green, rgb8(0,255,0)},
  {Key::cyan, rgb8(0,255,255)}, {Key::blue, rgb8(0,64,255)}, {Key::violet, rgb8(160,0,255)}, {Key::white, rgb8(255,255,255)}
};

inline IColor paint(Colour value) {
  // A neutral preview only. Fixture white points are not part of the API.
  const auto w = byteValue(value[3]) + byteValue(value[4]);
  const auto mix = [&](unsigned i) { return std::min(255u, byteValue(value[i]) + w); };
  return IColor(255, mix(0), mix(1), mix(2));
}
inline IRECT channelBox(unsigned index, unsigned channels) {
  const float step = 216.f / channels;
  const float x = 286 + step * index;
  return {x, 238, x + step - 5, 277};
}
// Native equivalents of the Toolbox theme tokens and PrimeVue primary contrast.
inline constexpr char titleFont[] = "ShowtimeTitle";
struct Palette {
  IColor canvas, surface, line, ink, muted, dim, accent, warning, hover, panel, field, selection;
};
inline const IColor orange = IColor::FromColorCode(0xf15a2c);
inline const auto rgb = [](int code) { return IColor::FromColorCode(code); };
inline const Palette darkTheme{
  rgb(0x101010), rgb(0x202020), rgb(0x42464e), rgb(0xf4f7fb), rgb(0xb2bfce), rgb(0x9198a1),
  rgb(0xff7344), rgb(0xf5b96f), rgb(0x353436), rgb(0x181818), rgb(0x171717), rgb(0x36221c)};
inline const Palette lightTheme{
  rgb(0xf9f9f9), rgb(0xffffff), rgb(0xc5c9d0), rgb(0x29282a), rgb(0x545e6c), rgb(0x717782),
  rgb(0xad3410), rgb(0x874000), rgb(0xe7e9ed), rgb(0xf1f2f4), rgb(0xffffff), rgb(0xffe9df)};

// Local editor settings. Only access these from the UI thread.
inline std::filesystem::path preferencePath(const char* file) {
  WDL_String base;
  AppSupportPath(base);
  if (!base.GetLength()) return {};
  return std::filesystem::u8path(base.Get()) / "Advatek" / "PixLite Mk3" / file;
}

inline std::string readPreference(const char* file) {
  std::ifstream input(preferencePath(file));
  std::string value;
  std::getline(input, value);
  return value;
}

inline void writePreference(const char* file, const char* value) {
  const auto path = preferencePath(file);
  if (path.empty()) return;
  std::error_code error;
  std::filesystem::create_directories(path.parent_path(), error);
  if (!error) std::ofstream(path) << value << '\n';
}

// Read once per loaded module. Opening a second editor must not undo a choice
// in the first one if the application support directory is read-only.
inline std::atomic<int>& sharedLanguage() {
  static std::atomic<int> selected{i18n::preference(readPreference("language.txt"))};
  return selected;
}

inline IRECT mirror(IRECT r, bool rtl) {
  return rtl ? IRECT(PLUG_WIDTH-r.R, r.T, PLUG_WIDTH-r.L, r.B) : r;
}

inline void drawLabel(IGraphics&, const IText&, const IRECT&, const std::string&,
               const i18n::Language* source = nullptr, bool userText = false);

inline IText type(float size, IColor color, EAlign align = EAlign::Near) {
  return IText(size + 2.f, color, font, align);
}

class Panel final : public IControl {
public:
  Panel(IBitmap white, IBitmap colour)
      : IControl(IRECT(0, 0, PLUG_WIDTH, PLUG_HEIGHT)), white_(white), colour_(colour) {
    SetIgnoreMouse(true);
    light_ = readPreference("appearance.txt") == "light";
  }
  void refreshLanguage();
  std::optional<int> choice;
  int locale = 0;
  const int system = i18n::resolve(i18n::systemTag());
  pixlite::EditorText renderer;
  bool rtl() const { return i18n::languages[locale].rtl(); }
  const char* t(Key key) const { return i18n::text(locale, key); }
  const char* fade(int index) const {
    static const char* times[] = {"", "100 ms", "250 ms", "500 ms", "1 s", "2 s", "5 s"};
    return index ? times[index] : t(Key::cut);
  }
  void selectLanguage(int value) {
    if (value < i18n::systemChoice || value >= static_cast<int>(i18n::languages.size())) return;
    sharedLanguage().store(value);
    writePreference("language.txt", value == i18n::systemChoice ? "system" : i18n::languages[value].tag);
  }
  void preview(bool active, pixlite::Colour value, unsigned channels, bool presets) {
    if (active == showColour_ && (!active || (preview_ == value && channels_ == channels && presets_ == presets))) return;
    channels_ = channels;
    presets_ = presets;
    showColour_ = active;
    preview_ = value;
    SetDirty(false);
  }
  bool showingColour() const { return showColour_; }
  bool isLight() const { return light_; }
  const Palette& colors() const { return light_ ? lightTheme : darkTheme; }
  void toggle() {
    light_ = !light_;
    GetUI()->SetAllControlsDirty();
    writePreference("appearance.txt", light_ ? "light" : "dark");
  }
  void Draw(IGraphics& g) override {
    const auto& c = colors();
    g.FillRect(c.canvas, mRECT);
    g.FillRect(c.panel, IRECT(0, 356, 640, 440));
    for (float y : {54.f, 155.f, 356.f}) g.DrawLine(c.line, 0, y, 640, y);
    const auto& logo = light_ ? colour_ : white_;
    if (logo.IsValid() && logo.W() > 0) {
      // The two 1300 px exports have identical lettering but different padding.
      // DrawFittedBitmap stretches both axes. Scale uniformly and align the
      // visible centre of the white artwork, 16 px above its canvas centre.
      constexpr float width = 142.f;
      const float height = width * logo.H() / logo.W();
      const float centre = 27.f + (light_ ? 0.f : height * (16.f / 384.f));
      g.DrawFittedBitmap(logo, {12, centre - height/2, 12 + width, centre + height/2});
    } else g.DrawText(IText(23, c.ink, titleFont, EAlign::Near), "Advatek", IRECT(22, 0, 154, 54));
    g.DrawLine(c.line, 163, 14, 163, 40);
    drawLabel(g, IText(20, c.ink, titleFont, EAlign::Near), IRECT(176, 0, 370, 54), u8"PixLite\u00ae Mk3 SHOWTime\u2122", &i18n::languages.front());
    const IText label(16, c.ink, heading, EAlign::Near);
    const auto field = [&](Key key, IRECT bounds) {
      drawLabel(g, label, mirror(bounds, rtl()), t(key));
    };
    field(Key::controller, {22,60,155,83});
    if (showColour_) {
      field(presets_ ? Key::presets : Key::swatches, {22,212,150,238});
      auto strip = mirror({154,217,274,233}, rtl());
      g.FillRoundRect(paint(preview_), strip, 5);
      g.DrawRoundRect(c.line, strip, 5);
      const Key names[] = {Key::red, Key::green, Key::blue};
      const char* letters[] = {"R","G","B","W","X"};
      for (unsigned i = 0; i < channels_; ++i) {
        const auto box = channelBox(i, channels_);
        const IRECT bounds{box.L,212,box.R,238};
        if (channels_ == 3) field(names[i], bounds);
        else g.DrawText(IText(15,c.ink,heading,EAlign::Center), letters[i], mirror(bounds, rtl()));
      }
      field(Key::colourFade, {502,212,618,238});
    } else {
      field(Key::sceneList, {22,212,164,238});
      drawLabel(g, IText(14,c.muted,font,EAlign::Far), mirror({168,212,365,238},rtl()), t(Key::studio));
      field(Key::playback, {374,212,494,238});
      field(Key::fadeIn, {502,212,618,238});
    }
    field(Key::pixelIntensity, {22,282,180,309});
  }
private:
  IBitmap white_, colour_;
  unsigned channels_ = 3;
  bool presets_ = false;
  bool light_ = false, showColour_ = false;
  pixlite::Colour preview_{};
};

inline Panel& panelFor(IGraphics& g) { return *static_cast<Panel*>(g.GetControlWithTag(panelTag)); }

inline void drawLabel(IGraphics& g, const IText& style, const IRECT& box,
               const std::string& value, const i18n::Language* source, bool userText) {
  auto& panel = panelFor(g);
  const auto& language = source ? *source : i18n::languages[panel.locale];
  panel.renderer.draw(g, style, box, value, language, panel.rtl(), userText);
}

class Label : public ITextControl {
public:
  Label(IRECT box, IText style) : ITextControl(box, "", style) {}
  void update(const std::string& value, bool warning) {
    if (value == GetStr() && warning == warning_) return;
    warning_ = warning;
    SetStr(value.c_str());
    IRECT measured;
    SetTooltip(GetUI()->MeasureText(GetText(), value.c_str(), measured) > mRECT.W() ? value.c_str() : "");
    SetDirty(false);
  }
  void Draw(IGraphics& g) override {
    const auto& c = panelFor(g).colors();
    const auto color = warning_ ? c.warning : GetTag() == messageTag ? c.ink : c.muted;
    drawLabel(g, GetText().WithFGColor(color), mRECT, GetStr());
  }
private:
  bool warning_ = false;
};

// Status stays separate from the action. A blocked instance is still armed
// and must remain possible to disarm even while the host suppresses output.
class OutputBadge final : public IControl {
public:
  OutputBadge() : IControl({376,11,484,43}) {
    SetIgnoreMouse(true);
    SetAccessibleRole(EAccessibleRole::Label);
  }
  void display(const Panel& panel, bool armed, bool manual) {
    const auto state = !armed ? Key::off : manual ? Key::armed : Key::blocked;
    const auto* label = panel.t(state);
    if (state == state_ && label_ == label) return;
    // Animate confirmed transitions only, never initialisation or a locale change.
    if (state != state_) {
      const bool animate = !label_.empty() && state != Key::blocked &&
                           state_ != Key::blocked && motionAllowed();
      motion_ = {position(), state == Key::armed ? 1.f : 0.f};
      if (animate) SetAnimation([](IControl* badge) {
        // Redraw both regions on the same clock, including the final frame.
        badge->GetUI()->GetControlWithTag(armTag)->SetDirty(false);
        DefaultAnimationFunc(badge);
      }, OutputMotion::durationMs);
      else if (GetAnimationFunction()) OnEndAnimation();
    }
    // The state, contrast and accessible text always change immediately.
    state_ = state;
    label_ = label;
    SetAccessibleLabel(label);
    SetDirty(false);
  }
  void drawActionMotion(IGraphics& g, const IRECT& box, IColor ink) {
    if (!GetAnimationFunction()) return;
    const bool rtl = panelFor(g).rtl();
    const float t = std::clamp(static_cast<float>(GetAnimationProgress()), 0.f, 1.f);
    const float x = rtl ? box.R-17 : box.L+17;
    const float length = (box.W()-28) * position();
    const float left = rtl ? box.R-14-length : box.L+14;
    // Brief confirmation only. The button always names the next action.
    g.DrawCircle(ink.WithOpacity(1.f-t), x, box.MH(), state_ == Key::off ? 12-8*t : 4+8*t, nullptr, 2);
    g.FillRect(ink.WithOpacity(1.f-t*t*t), {left, box.B-5, left+length, box.B-3});
  }
  void Draw(IGraphics& g) override {
    const auto& panel = panelFor(g);
    const auto& c = panel.colors();
    const bool active = state_ == Key::armed;
    const auto ink = active ? darkTheme.canvas : state_ == Key::blocked ? c.warning : c.ink;
    g.FillRoundRect(active ? orange : c.surface, mRECT, 6);
    if (!active)
      g.DrawRoundRect(state_ == Key::blocked ? c.warning : c.muted, mRECT.GetPadded(-.5f), 6);
    const float amount = position();
    auto text = mRECT;
    text.B -= 2;
    const auto x = panel.rtl() ? text.R - 12 : text.L + 12, y = text.MH();
    if (panel.rtl()) { text.L += 4; text.R -= 21; }
    else { text.L += 21; text.R -= 4; }
    // Keep the label and centre glyph stable while a single ring settles.
    if (GetAnimationFunction()) {
      const float t = std::clamp(static_cast<float>(GetAnimationProgress()), 0.f, 1.f);
      const float radius = state_ == Key::off ? 10.f - 5.f*t : 5.f + 5.f*t;
      g.DrawCircle(ink.WithOpacity(1.f - t), x, y, radius, nullptr, 1.5f);
    }
    if (state_ == Key::off) g.DrawCircle(ink, x, y, 4, nullptr, 1.5f);
    else if (state_ == Key::armed) g.FillCircle(ink, x, y, 4.5f);
    else {
      g.DrawLine(ink, x-2, y-4, x-2, y+4, nullptr, 2);
      g.DrawLine(ink, x+2, y-4, x+2, y+4, nullptr, 2);
    }
    if (amount > 0.f) {
      const auto length = (mRECT.W() - 16) * amount;
      const auto left = panel.rtl() ? mRECT.R - 8 - length : mRECT.L + 8;
      g.FillRect(active ? ink : c.muted,
                 {left, mRECT.B-4, left+length, mRECT.B-2});
    }
    const auto* badgeFont = i18n::languages[panel.locale].nativeText() ? heading : titleFont;
    drawLabel(g, IText(14, ink, badgeFont, EAlign::Center), text, label_);
  }
private:
  float position() {
    return GetAnimationFunction() ? motion_.position(static_cast<float>(GetAnimationProgress())) : motion_.target;
  }
  OutputMotion motion_;
  Key state_ = Key::off;
  std::string label_;
};

class ThemeSwitch final : public IControl {
public:
  explicit ThemeSwitch(Panel& panel) : IControl(IRECT(583, 10, 618, 44)), panel_(panel) {
    SetAccessibleRole(EAccessibleRole::Button);
    describe();
  }
  void Draw(IGraphics& g) override {
    const auto& c = panel_.colors();
    const auto bg = GetMouseIsOver() ? c.hover : c.surface;
    const auto x = mRECT.MW(), y = mRECT.MH();
    g.FillRoundRect(bg, mRECT, 7);
    g.DrawRoundRect(c.line, mRECT.GetPadded(-0.5f), 7);
    if (panel_.isLight()) {
      g.FillCircle(c.ink, x, y, 8);
      g.FillCircle(bg, x + 3, y - 3, 7);
    } else {
      g.DrawCircle(c.ink, x, y, 4, nullptr, 1.5f);
      for (int i = 0; i < 8; ++i) {
        const auto dx = std::cos(i * 0.78539816f), dy = std::sin(i * 0.78539816f);
        g.DrawLine(c.ink, x + 7*dx, y + 7*dy, x + 10*dx, y + 10*dy, nullptr, 1.5f);
      }
    }
  }
  void OnMouseUp(float x, float y, const IMouseMod&) override {
    if (GetUI()->GetKeyboardFocus() == this) GetUI()->SetKeyboardFocus(nullptr);
    if (mRECT.Contains(x, y)) { panel_.toggle(); describe(); }
  }
  void describe() {
    const char* label = panel_.t(panel_.isLight() ? Key::dark : Key::light);
    SetTooltip(label);
    SetAccessibleLabel(label);
  }
private:
  Panel& panel_;
};
} // namespace pixlite::editor
