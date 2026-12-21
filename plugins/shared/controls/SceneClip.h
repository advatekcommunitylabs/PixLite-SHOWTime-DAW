#pragma once

#include "automation/SceneMidi.h"
#include <filesystem>
#include <fstream>
#include <string_view>

namespace pixlite::editor {
// Export on the editor thread only. Never interpret a device filename as a path.
class SceneClip final : public IControl {
public:
  explicit SceneClip(CueEngine& engine) : IControl({289,238,366,277}), engine_(engine) {}
  ~SceneClip() override {
    // Retain the source until the host has finished importing the drag.
    std::error_code ec;
    for (const auto& path : exports_) {
      std::filesystem::remove(path, ec);
      std::filesystem::remove(path.parent_path(), ec);
    }
  }
  void Draw(IGraphics& g) override {
    const auto& c = panelFor(g).colors();
    const auto box = mRECT.GetPadded(-1.f);
    g.FillRoundRect(GetMouseIsOver() ? c.hover : c.surface, box, 6);
    g.DrawRoundRect(c.line, box, 6);
    for (int col = 0; col < 2; ++col)
      for (int row = -1; row <= 1; ++row)
        g.FillCircle(c.accent, box.L+11+5*col, box.MH()+5*row, 1.4f);
    g.DrawText(IText(14,c.ink,heading,EAlign::Center), "MIDI", {box.L+18,box.T,box.R,box.B});
  }
  void OnMouseDown(float, float, const IMouseMod& mod) override { ready_ = mod.L; }
  void OnMouseUp(float, float, const IMouseMod&) override { ready_ = false; }
  void OnMouseDrag(float, float, float, float, const IMouseMod& mod) override {
    if (!mod.L || !ready_) return;
    ready_ = false;
    if (!exportClip()) GetUI()->ShowMessageBox(panelFor(*GetUI()).t(Key::clipError), PLUG_NAME, kMB_OK);
  }
private:
  bool exportClip() {
    namespace fs = std::filesystem;
    try {
      const auto file = engine_.selection().cue;
      const auto pitch = engine_.bindClip(file);
      if (!pitch) return false;
      const auto bytes = sceneMidi(*pitch);
      std::string name = file.substr(0,file.rfind('.'));
      for (char& ch : name)
        if (static_cast<unsigned char>(ch) < 32 || std::string_view("\\/:*?\"<>|").find(ch) != std::string_view::npos) ch = '_';
      const auto dir = fs::temp_directory_path() / ("PixLite-" + std::to_string(
          std::chrono::steady_clock::now().time_since_epoch().count()));
      if (!fs::create_directory(dir)) return false;
      const auto path = dir / fs::u8path(name + ".mid");
      exports_.push_back(path);
      std::ofstream stream(path, std::ios::binary);
      stream.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
      stream.close();
      return stream && GetUI()->InitiateExternalFileDragDrop(path.u8string().c_str(), mRECT);
    } catch (const std::filesystem::filesystem_error&) {
      return false;
    }
  }
  std::vector<std::filesystem::path> exports_;
  CueEngine& engine_;
  bool ready_ = false;
};
} // namespace pixlite::editor
