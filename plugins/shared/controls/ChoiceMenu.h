#pragma once

#include "Panel.h"

namespace pixlite::editor {
// A single modal layer keeps clicks on a menu from reaching Arm or Play Now.
class ChoiceMenu final : public IControl {
public:
  using Choices = std::vector<std::string>;
  ChoiceMenu() : IControl(IRECT(0,0,PLUG_WIDTH,PLUG_HEIGHT)) {
    SetAccessibleRole(EAccessibleRole::ComboBox);
    Hide(true);
  }
  void cancel() { if (!IsHidden()) close(-1); }
  void open(IControl& owner, Choices labels, int current, std::function<void(int)> pick) {
    if (labels.empty()) return;
    owner_ = &owner;
    labels_ = std::move(labels);
    pick_ = std::move(pick);
    selected_ = current;
    highlight_ = std::clamp(current, 0, count()-1);
    const auto anchor = owner.GetRECT();
    row = isLanguage() ? 24.f : 31.f;
    const float above = anchor.T - 10, below = PLUG_HEIGHT - anchor.B - 10;
    const float available = std::max(above, below);
    visible_ = std::min(count(), static_cast<int>((available - 2*pad) / row));
    paging_ = count() > visible_;
    if (paging_) visible_ = static_cast<int>((available - 2*(pad + arrow)) / row);
    first_ = std::clamp(highlight_ - visible_/2, 0, count() - visible_);
    const float height = visible_ * row + 2 * inset();
    const float y = height <= below ? anchor.B + 3 : anchor.T - height - 3;
    float width = isLanguage() ? 268.f : anchor.W() - 2;
    if (!isLanguage()) {
      for (const auto& label : labels_) {
        // Allow long Unicode filenames room without shaping the entire
        // controller library when the menu opens.
        if (userText() && pixlite::EditorText::nonAscii(label)) {
          width = PLUG_WIDTH - 32.f;
          break;
        }
        IRECT measured;
        const auto textWidth = GetUI()->MeasureText(type(15,COLOR_BLACK), label.c_str(), measured);
        width = std::max(width, textWidth + (isCue() ? 112.f : 46.f));
      }
    }
    width = std::min(width, PLUG_WIDTH - 32.f);
    const float x = std::clamp(panelFor(*GetUI()).rtl() ? anchor.R - width : anchor.L+1,
                               16.f, PLUG_WIDTH - 16 - width);
    box_ = IRECT(x, y, x + width, y + height);
    Hide(false);
    GetUI()->SetModalControl(this);
    GetUI()->SetKeyboardFocus(this, 0, false);
    update();
  }
  void Draw(IGraphics& g) override {
    const auto& c = panelFor(g).colors();
    g.FillRoundRect(IColor(48,0,0,0), IRECT(box_.L-2,box_.T+2,box_.R+2,box_.B+4), 9);
    g.FillRoundRect(c.surface, box_, 7);
    g.DrawRoundRect(c.line, box_, 7);
    for (int i = first_; i < first_ + visible_; ++i) {
      const float top = box_.T + inset() + row*(i-first_);
      const IRECT cell(box_.L + pad, top, box_.R - pad, top + row);
      if (i == highlight_ || i == selected_)
        g.FillRoundRect(i == selected_ ? c.selection : c.hover, cell, 4);
      const bool rtl = panelFor(g).rtl();
      const float x = rtl ? cell.R - 12 : cell.L + 12, y = cell.MH();
      if (i == selected_) {
        g.DrawLine(c.accent, x-5, y, x-1, y+4, nullptr, 2);
        g.DrawLine(c.accent, x-1, y+4, x+6, y-4, nullptr, 2);
      }
      const auto& name = labels_[i];
      const auto fg = i == selected_ ? c.accent : c.ink;
      const float side = isCue() ? 76.f : isLanguage() ? 60.f : 7.f;
      drawLabel(g, type(15, fg), {cell.L+(rtl?side:25), top, cell.R-(rtl?25:side), top+row},
                name, isLanguage() && i > 0 ? &menuLanguage(i) : nullptr, userText());
      const IRECT badge(rtl ? cell.L+5 : cell.R-side,top,rtl ? cell.L+side : cell.R-5,top+row);
      if (isCue()) {
        const bool playlist = name.size() >= 3 && name.compare(name.size()-3, 3, ".pl") == 0;
        drawLabel(g, IText(14,c.muted,font,EAlign::Far), badge, panelFor(g).t(playlist ? Key::playlist : Key::scene));
      } else if (isLanguage() && menuLanguage(i).beta) {
        g.DrawText(IText(13,c.warning,heading,EAlign::Center),"Beta",badge);
      }
    }
    if (paging_) {
      for (int dir : {-1, 1}) {
        const float x = box_.MW(), y = dir < 0 ? box_.T + inset()/2 : box_.B - inset()/2;
        const auto color = (dir < 0 ? first_ > 0 : first_ + visible_ < count()) ? c.ink : c.line;
        g.DrawLine(color, x-5,y-2*dir,x,y+2*dir,nullptr,1.5f);
        g.DrawLine(color, x,y+2*dir,x+5,y-2*dir,nullptr,1.5f);
      }
    }
  }
  void OnMouseOver(float x, float y, const IMouseMod&) override {
    const int item = hit(x,y);
    if (item >= 0 && highlight_ != item) { highlight_ = item; update(); }
  }
  void OnMouseDown(float x, float y, const IMouseMod& mod) override {
    pressed_ = mod.L ? hit(x,y) : -1;
  }
  void OnMouseUp(float x, float y, const IMouseMod&) override {
    const int item = hit(x,y);
    if (item != pressed_ || item == -1) close(-1);
    else if (item < -1) scroll(item == -2 ? -visible_ : visible_);
    else close(item);
  }
  void OnMouseWheel(float, float, const IMouseMod&, float d) override {
    if (paging_ && d != 0) scroll(d > 0 ? -1 : 1);
  }
  bool OnKeyDown(float, float, const IKeyPress& key) override {
    switch (key.VK) {
      case kVK_ESCAPE: close(-1); return true;
      case kVK_RETURN: case kVK_SPACE: close(highlight_); return true;
      case kVK_UP: highlight_ = std::max(0, highlight_-1); break;
      case kVK_DOWN: highlight_ = std::min(count()-1, highlight_+1); break;
      case kVK_HOME: highlight_ = 0; break;
      case kVK_END: highlight_ = count()-1; break;
      default: return false;
    }
    first_ = std::clamp(first_, highlight_ - visible_ + 1, highlight_);
    update();
    return true;
  }
private:
  static constexpr float pad = 4, arrow = 20;
  float row = 31;
  bool isLanguage() const { return owner_->GetTag() == languageTag; }
  float inset() const { return pad + (paging_ ? arrow : 0); }
  bool isCue() const { return owner_->GetTag() == cueTag; }
  bool userText() const { return isCue() || owner_->GetTag() == deviceTag; }
  const i18n::Language& menuLanguage(int item) {
    return i18n::languages[item == 0 ? panelFor(*GetUI()).system : item - 1];
  }
  int count() const { return static_cast<int>(labels_.size()); }
  int hit(float x, float y) const {
    if (!box_.Contains(x,y)) return -1;
    if (y < box_.T + inset()) return paging_ ? -2 : -1;
    if (y >= box_.B - inset()) return paging_ ? -3 : -1;
    return first_ + static_cast<int>((y - box_.T - inset()) / row);
  }
  void scroll(int by) {
    first_ = std::clamp(first_ + by, 0, count() - visible_);
    highlight_ = std::clamp(highlight_, first_, first_ + visible_-1);
    update();
  }
  void update() {
    std::string description = labels_[highlight_];
    if (isLanguage() && menuLanguage(highlight_).beta)
      description += " Beta";
    SetAccessibleLabel(description.c_str());
    IRECT measured;
    const auto* label = labels_[highlight_].c_str();
    const float width = GetUI()->MeasureText(type(15, COLOR_BLACK), label, measured);
    SetTooltip((userText() && pixlite::EditorText::nonAscii(label)) ||
               width > box_.W() - (isCue() ? 109.f : 40.f) ? label : "");
    SetDirty(false);
  }
  void close(int item) {
    auto pick = std::move(pick_);
    GetUI()->SetModalControl(nullptr);
    GetUI()->SetKeyboardFocus(nullptr);
    Hide(true);
    GetUI()->SetAllControlsDirty();
    if (item >= 0 && item < count() && item != selected_ && !owner_->IsDisabled()) pick(item);
  }
  IControl* owner_ = nullptr;
  IRECT box_;
  Choices labels_;
  std::function<void(int)> pick_;
  int selected_ = -1, highlight_ = 0, first_ = 0, visible_ = 0, pressed_ = -1;
  bool paging_ = false;
};
} // namespace pixlite::editor
