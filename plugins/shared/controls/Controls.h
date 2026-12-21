#pragma once

#include "ChoiceMenu.h"
#include "ChannelEdit.h"
#include "localisation/EditorMessages.h"

namespace pixlite::editor {
enum class ButtonStyle { plain, choice, segment, arm, play };
class Button : public IControl {
public:
  using Choices = std::vector<std::string>;
  using Action = std::function<void(Button&)>;
  Button(IRECT bounds, const char* label, ButtonStyle style, Action action)
      : IControl(bounds), label_(label), style_(style), action_(std::move(action)) {
    SetAccessibleRole(style == ButtonStyle::choice ? EAccessibleRole::ComboBox : EAccessibleRole::Button);
    SetAccessibleLabel(label);
  }
  void update(std::string label, bool enabled, bool selected = false) {
    if (IsDisabled() == enabled) SetDisabled(!enabled);
    if (label == label_ && selected_ == selected) return;
    label_ = std::move(label);
    selected_ = selected;
    SetAccessibleLabel((selected && style_ == ButtonStyle::segment ? label_ + ", " + panelFor(*GetUI()).t(Key::selected) : label_).c_str());
    if (style_ == ButtonStyle::choice) {
      IRECT measured;
      const auto style = IText(18, COLOR_BLACK, selected_ ? heading : font, EAlign::Near);
      const auto width = GetUI()->MeasureText(style, label_.c_str(), measured);
      SetTooltip(pixlite::EditorText::nonAscii(label_) ||
                 width > mRECT.W() - (selected_ ? 24.f : 40.f) ? label_.c_str() : "");
    }
    SetDirty(false);
  }
  void Draw(IGraphics& g) override {
    const auto& c = panelFor(g).colors();
    const bool menu = style_ == ButtonStyle::choice;
    const bool disarm = style_ == ButtonStyle::arm && selected_;
    const bool primary = !IsDisabled() && !disarm &&
                         (style_ == ButtonStyle::play || style_ == ButtonStyle::arm);
    const bool locked = menu && selected_;
    const auto fg = primary ? COLOR_BLACK : locked ? c.ink : selected_ ? c.accent : IsDisabled() ? c.dim : c.ink;
    const bool over = !IsDisabled() && GetMouseIsOver();
    const bool tinted = selected_ && !locked && (!disarm || over);
    const auto bg = primary ? orange : tinted ? c.selection : over ? c.hover : menu ? c.field : c.surface;
    const bool highlighted = primary || (selected_ && !locked);
    const auto border = over && primary ? c.ink : disarm ? c.accent :
                        highlighted ? orange : over ? c.muted : c.line;
    const auto box = mRECT.GetPadded(pressed_ ? -2.f : -1.f);
    g.FillRoundRect(bg, box, 6);
    g.DrawRoundRect(border, box, 6);
    if (style_ == ButtonStyle::arm)
      static_cast<OutputBadge*>(g.GetControlWithTag(stateTag))->drawActionMotion(g, box, fg);
    IRECT text = box;
    if (menu) {
      text.L += !locked && panelFor(g).rtl() ? 27 : 11;
      text.R -= locked || panelFor(g).rtl() ? 11 : 27;
    }
    if (menu && !locked) {
      const float x = panelFor(g).rtl() ? box.L+16 : box.R-16, y = box.MH();
      g.DrawLine(fg, x-4, y-2, x, y+2, nullptr, 1.6f);
      g.DrawLine(fg, x, y+2, x+4, y-2, nullptr, 1.6f);
    } else if (style_ == ButtonStyle::play && !panelFor(g).showingColour()) {
      const float x = box.L + 16, y = box.MH();
      g.FillTriangle(fg, x, y-6, x, y+6, x+9, y);
      text.L += 14;
    }
    drawLabel(g, IText(18, fg, primary || selected_ ? heading : font,
                       menu ? EAlign::Near : EAlign::Center), text, label_, nullptr,
              GetTag() == deviceTag || GetTag() == cueTag);
  }
  void OnMouseDown(float, float, const IMouseMod& mod) override {
    pressed_ = mod.L && !IsDisabled();
    SetDirty(false);
  }
  void OnMouseUp(float x, float y, const IMouseMod&) override {
    const bool activate = pressed_ && !IsDisabled() && mRECT.Contains(x,y);
    pressed_ = false;
    SetDirty(false);
    // iPlug focuses a clicked button. Do not let the next DAW transport
    // keystroke click it again. A menu or text prompt can take its own focus.
    if (GetUI()->GetKeyboardFocus() == this) GetUI()->SetKeyboardFocus(nullptr);
    if (activate) action_(*this);
  }
  void present(Choices choices, int current, std::function<void(int)> pick) {
    auto* menu = static_cast<ChoiceMenu*>(GetUI()->GetControlWithTag(menuTag));
    menu->open(*this, std::move(choices), current, std::move(pick));
  }
  void editAddress(pixlite::CueEngine& engine) {
    onText_ = [&engine](const char* text) {
      return engine.selection().device.ip == text || engine.manualIp(text);
    };
    const auto current = engine.selection().device.ip;
    GetUI()->CreateTextEntry(*this, type(16, COLOR_BLACK, EAlign::Center),
                             GetUI()->GetControlWithTag(deviceTag)->GetRECT(), current.c_str());
  }
  void OnTextEntryCompletion(const char* text, int) override {
    if (text && *text && onText_ && !onText_(text))
      GetUI()->ShowMessageBox(panelFor(*GetUI()).t(Key::invalidIp), PLUG_NAME, kMB_OK);
  }
private:
  std::string label_;
  ButtonStyle style_;
  Action action_;
  bool selected_ = false, pressed_ = false;
  std::function<bool(const char*)> onText_;
};

class LanguageButton final : public Button {
public:
  explicit LanguageButton(Panel& panel)
      : Button({492,10,575,44}, "Language", ButtonStyle::choice, [&panel](Button& button) {
          Choices names{std::string(panel.t(Key::system)) + " (" + i18n::languages[panel.system].code + ")"};
          for (const auto& lang : i18n::languages) names.emplace_back(lang.nativeName);
          button.present(std::move(names), panel.choice.value_or(i18n::systemChoice) + 1, [&panel](int index) {
            panel.selectLanguage(index - 1);
          });
        }) {}
  void Draw(IGraphics& g) override {
    auto& panel = panelFor(g);
    const auto& c = panel.colors();
    const auto& lang = i18n::languages[panel.locale];
    g.FillRoundRect(GetMouseIsOver() ? c.hover : c.surface, mRECT, 7);
    g.DrawRoundRect(c.line, mRECT.GetPadded(-.5f), 7);
    const auto x = mRECT.L + 13, y = mRECT.MH();
    g.DrawCircle(c.ink,x,y,7);
    g.DrawEllipse(c.ink,x,y,3,7,0);
    g.DrawLine(c.ink,x-7,y,x+7,y);
    drawLabel(g, IText(14,c.ink,heading,EAlign::Center), {515,10,lang.beta?542.f:571.f,44}, lang.code);
    if (lang.beta) g.DrawText(IText(13,c.warning,heading,EAlign::Center), "Beta", {542,10,572,44});
  }
};

class Swatch final : public Button {
public:
  explicit Swatch(Action action)
      : Button({22,238,54,277}, "", ButtonStyle::plain, std::move(action)) {}
  void Draw(IGraphics& g) override {
    const auto& c = panelFor(g).colors();
    const auto x = mRECT.MW(), y = mRECT.MH();
    const auto radius = std::min(11.f, mRECT.W() / 2 - 4);
    g.FillCircle(paint(value_), x, y, radius);
    g.DrawCircle(c.line, x, y, radius);
    // White emitters can look identical in an RGB preview. Mark pure
    // W and X slots explicitly without inferring a colour temperature.
    if (!value_[0] && !value_[1] && !value_[2] && (bool(value_[3]) != bool(value_[4]))) {
      const auto ink = std::max(value_[3], value_[4]) > 32767 ? COLOR_BLACK : COLOR_WHITE;
      g.DrawText(IText(radius > 9 ? 13.f : 10.f, ink, heading, EAlign::Center),
                 value_[3] ? "W" : "X", mRECT);
    }
    if (GetMouseIsOver() || chosen_) g.DrawCircle(c.ink, x, y, radius+2, nullptr, 2);
  }
  Colour value() const { return value_; }
  void display(Colour value, bool chosen, const std::string& label) {
    if (value == value_ && chosen == chosen_ && label == description_) return;
    value_ = value;
    chosen_ = chosen;
    description_ = label;
    SetAccessibleLabel(label.c_str());
    SetDirty(false);
  }
private:
  Colour value_{};
  bool chosen_ = false;
  std::string description_;
};

// Inter has proportional digits. Anchor the units and reserve one cell per
// digit so changing the number of digits never moves adjacent fields.
inline void drawNumber(IGraphics& g, const IText& style, IRECT bounds,
                       const std::string& value, float cell) {
  for (auto it = value.rbegin(); it != value.rend(); ++it) {
    const char glyph[] = {*it, 0};
    const auto width = *it == '.' ? cell * 0.45f : *it == '%' ? cell * 1.5f : cell;
    g.DrawText(style, glyph, {bounds.R - width, bounds.T, bounds.R, bounds.B});
    bounds.R -= width;
  }
}

// Measure the localized spans independently from the animated values.
// A changing channel or percentage must not shrink or shift the hint.
class OutputLabel final : public Label {
public:
  using Label::Label;
  void display(int locale, const Status& status, bool manual) {
    const bool live = status.armed && manual && !status.scanning && !status.readingStatistics;
    const auto mode = status.selection.mode;
    channels_ = live && mode == OutputMode::colour && status.acceptedColour ? status.palette.channels : 0;
    if (channels_) accepted_ = *status.acceptedColour;
    cues_ = live && playsFiles(mode);
    level_ = live && (mode == OutputMode::both || mode == OutputMode::intensity);
    colour_ = mode == OutputMode::both && status.acceptedColour.has_value();
    count_ = status.acceptedCues;
    percent_ = status.acceptedLevel;
    if (percent_) *percent_ = i18n::levelPercent(*percent_);
    // Retain the complete localised sentence for assistive text and tooltips.
    update(i18n::outputMessage(locale, status, manual), false);
  }
  void Draw(IGraphics& g) override {
    if (!channels_ && !cues_ && !level_) return Label::Draw(g);
    const auto& panel = panelFor(g);
    const auto ink = panel.colors().ink;
    const auto bounds = [&](float l, float r) {
      return mirror({l, mRECT.T, r, mRECT.B}, panel.rtl());
    };
    const IText style(15, ink, font, EAlign::Center);
    if (!channels_) {
      // All anchors depend only on the active fields, never their values.
      const auto label = GetText().WithFGColor(ink);
      const auto divider = [&](float x) { g.DrawText(style, "/", bounds(x, x+18)); };
      float x = 22;
      if (cues_) {
        // Leave room for the entire unsigned count, centred independently.
        drawLabel(g, label, bounds(x, x+108), panel.t(Key::cues));
        drawLabel(g, style, bounds(x+110, x+188), std::to_string(count_), &i18n::languages.front());
        divider(x+188);
        x += 212;
      }
      if (colour_) {
        drawLabel(g, label, bounds(x, x+57), panel.t(Key::colour));
        divider(x+58);
        x += 80;
      }
      if (level_) {
        const float width = colour_ ? 144.f : 162.f;
        if (percent_) {
          drawLabel(g, label, bounds(x, x+width-46), panel.t(Key::level));
          drawNumber(g, style, bounds(x+width-42, x+width), std::to_string(*percent_) + "%", 9);
        } else drawLabel(g, label, bounds(x, x+width), panel.t(Key::noLevel));
        divider(x+width);
        x += width+24;
      }
      drawLabel(g, label, bounds(x, 618), panel.t(Key::unlock));
      return;
    }
    drawLabel(g, GetText().WithFGColor(ink), bounds(22, 166),
              i18n::colourText(panel.locale, Key::acceptedRGB, channels_));
    float x = 172;
    for (unsigned i = 0; i < channels_; ++i, x += 36)
      drawNumber(g, style, bounds(x, x+31), std::to_string(byteValue(accepted_[i])), 10);
    drawNumber(g, style, bounds(x+5, x+49), std::to_string(percent_.value_or(0)) + "%", 9);
    drawLabel(g, GetText().WithFGColor(ink), bounds(x+62, 618),
              i18n::colourText(panel.locale, Key::tap, channels_));
  }
private:
  Colour accepted_{};
  unsigned channels_ = 0, count_ = 0;
  bool cues_ = false, level_ = false, colour_ = false;
  std::optional<unsigned> percent_;
};

class Channel final : public IControl {
public:
  Channel(float x, int parameter, const char* name) : IControl({x,238,x+64,277}, parameter) {
    SetText(IText(16, COLOR_BLACK, font, EAlign::Far));
    SetAccessibleLabel(name);
    DisablePrompt(false);
  }
  void OnMouseDown(float, float y, const IMouseMod&) override {
    drag_ = ChannelDrag{GetValue() * 255., y};
  }
  void OnMouseDrag(float, float y, float, float, const IMouseMod& mod) override {
    if (drag_) {
      if (auto value = drag_->move(y, mod.S)) SetValueFromUserInput(*value);
    }
  }
  void OnMouseUp(float x, float y, const IMouseMod&) override {
    const bool click = drag_ && !drag_->moving && mRECT.Contains(x, y);
    drag_.reset();
    if (click) edit();
  }
  void OnMouseDblClick(float, float, const IMouseMod&) override {
    drag_.reset();
    edit();
  }
  void OnTextEntryCompletion(const char* text, int) override {
    if (!text) return;
    if (auto byte = channelEntry(text, initial_)) {
      GetDelegate()->BeginInformHostOfParamChangeFromUI(GetParamIdx());
      SetValueFromUserInput(*byte / 255.);
      GetDelegate()->EndInformHostOfParamChangeFromUI(GetParamIdx());
    }
  }
  void Draw(IGraphics& g) override {
    const auto& c = panelFor(g).colors();
    const auto box = mRECT.GetPadded(-1);
    g.FillRoundRect(c.field, box, 6);
    g.DrawRoundRect(GetMouseIsOver() ? c.muted : c.line, box, 6);
    drawNumber(g, IText(16, c.ink, font, EAlign::Center), digits(), std::to_string(byte()), 10.5f);
    const float width = (box.W() - 10.f) * static_cast<float>(GetValue());
    if (width > 0) g.FillRect(c.accent, {box.L+5, box.B-4, box.L+5+width, box.B-2});
  }
private:
  unsigned byte() const { return static_cast<unsigned>(std::lround(GetValue() * 255)); }
  IRECT digits() const { return {mRECT.MW()-16, mRECT.T+2, mRECT.MW()+16, mRECT.B-4}; }
  void edit() {
    initial_ = byte();
    auto box = digits();
    box.L = mRECT.L;
    box.R = std::min(mRECT.R, box.R + 2.f); // allow for native text field insets
    GetUI()->CreateTextEntry(*this, GetText(), box, std::to_string(initial_).c_str(), kNoValIdx);
  }
  unsigned initial_ = 0;
  std::optional<ChannelDrag> drag_;
};

class IntensityFader final : public ISliderControlBase {
public:
  explicit IntensityFader(int parameter)
      : ISliderControlBase(IRECT(22, 307, 618, 345), parameter, EDirection::Horizontal) {
    mHideCursorOnDrag = false;
    SetAccessibleRole(EAccessibleRole::Slider);
    // The native numeric prompt uses the control's text style, independent of Draw().
    SetText(type(18, COLOR_BLACK, EAlign::Center));
    DisablePrompt(false);

  }
  void OnResize() override {
    ISliderControlBase::OnResize();
    mTrackBounds.L += 10;
    mTrackBounds.R = 511;
  }
  void OnMouseDown(float x, float y, const IMouseMod& mod) override {
    if (x >= 530 || mod.R) PromptUserInput(valueBox);
    else ISliderControlBase::OnMouseDown(x,y,mod);
  }
  void OnMouseDrag(float x,float y,float dx,float dy,const IMouseMod& mod) override {
    if (mMouseDown) ISliderControlBase::OnMouseDrag(x,y,dx,dy,mod);
  }
  void OnMouseDblClick(float, float, const IMouseMod&) override { PromptUserInput(valueBox); }
  void Draw(IGraphics& g) override {
    const auto& c = panelFor(g).colors();
    const auto color = IsDisabled() ? c.dim : panelFor(g).isLight() ? orange : c.accent;
    const float y = mRECT.MH(), x = mTrackBounds.L + mTrackBounds.W() * static_cast<float>(GetValue());
    g.FillRoundRect(c.line, IRECT(mTrackBounds.L,y-3,mTrackBounds.R,y+3),3);
    if (x > mTrackBounds.L) g.FillRoundRect(color, IRECT(mTrackBounds.L,y-3,x,y+3),3);
    for (int i = 0; i <= 4; ++i) {
      const float tick = mTrackBounds.L + mTrackBounds.W() * i / 4;
      g.DrawLine(c.dim, tick, y+10, tick, y+14);
    }
    g.FillCircle(color, x, y, 9);
    g.FillCircle(c.canvas, x, y, 3);
    g.FillRoundRect(c.field, valueBox, 6);
    char percent[24];
    std::snprintf(percent, sizeof(percent), "%.1f%%", GetValue() * 100);
    const auto style = IText(18, IsDisabled() ? c.dim : c.accent, font, EAlign::Center);
    drawNumber(g, style, valueBox.GetPadded(-7), percent, 11.5f);
  }
private:
  const IRECT valueBox{532,308,617,344};
};
} // namespace pixlite::editor
