#include "PixLiteSHOWTimeDAWPlugin.h"

#if IPLUG_EDITOR
#include "controls/Controls.h"
#if PLUG_DOES_MIDI_IN
#include "controls/SceneClip.h"
#endif
#include "parameters/Parameters.h"
#include "OperatorPassword.h"
#include "localisation/EditorMessages.h"

using namespace iplug;
using namespace iplug::igraphics;
using namespace pixlite::editor;
using pixlite::fadeTimes;
using pixlite::toLevel;

// Defined by iPlug2's entry-point header in the format-specific translation unit.
namespace iplug::igraphics {
IGraphics* MakeGraphics(IGEditorDelegate& delegate, int width, int height, int fps, float scale);
}

void Panel::refreshLanguage() {
  const int selected = sharedLanguage().load();
  if (choice == selected) return;
  auto* g = GetUI();
  static_cast<ChoiceMenu*>(g->GetControlWithTag(menuTag))->cancel();
  const bool wasRtl = rtl();
  choice = selected;
  locale = selected == i18n::systemChoice ? system : selected;
  // Keep the technical fader and header fixed. Mirror the editable groups.
  if (wasRtl != rtl()) {
    auto flip = [g](int tag) {
      auto* control = g->GetControlWithTag(tag);
      control->SetTargetAndDrawRECTs(mirror(control->GetRECT(),true));
    };
    for (int tag : {deviceTag,scanTag,addressTag,connectTag,connectionTag,cueModeTag,bothModeTag,
                    levelModeTag,colourModeTag,cueTag,repeatTag,fadeTag,
                    armTag,playTag,hintTag}) flip(tag);
  }
  const auto& lang = i18n::languages[locale];
  const std::string description = std::string(t(Key::language)) + " / " + lang.nativeName +
                                  (lang.beta ? std::string(" / ") + t(Key::beta) : "");
  g->GetControlWithTag(languageTag)->SetTooltip(description.c_str())->SetAccessibleLabel(description.c_str());
  static_cast<ThemeSwitch*>(g->GetControlWithTag(themeTag))->describe();
  g->GetControlWithTag(levelTag)->SetAccessibleLabel(t(Key::pixelIntensity));
  const Key channels[] = {Key::red, Key::green, Key::blue, Key::white};
  for (int i = 0; i < 5; ++i)
    g->GetControlWithTag(redTag+i)->SetAccessibleLabel(i == 4 ? "X / Extra" : t(channels[i]));
  g->SetAllControlsDirty();
}

void PixLiteSHOWTimeDAWPlugin::configureEditor() {
  mMakeGraphicsFunc = [&] { return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS, 1.f); };
  mLayoutFunc = [&](IGraphics* g) {
    // Native text prompts must use registered, static font faces too.
    auto load = [g](const char* id, const char* file, ETextStyle style) {
      return g->LoadFont(id, file) || g->LoadFont(id, "Arial", style);
    };
    if (!load(font, "Inter-Regular.ttf", ETextStyle::Normal) ||
        !load(heading, "Inter-SemiBold.ttf", ETextStyle::Bold)) return;
    if (!g->LoadFont(titleFont, "Forma DJR Display", ETextStyle::Bold))
      load(titleFont, "Inter-SemiBold.ttf", ETextStyle::Bold);
    g->EnableMouseOver(true);
    g->EnableTooltips(true);
    g->EnableKeyboardNavigation(true);
    g->SetFocusRingColor(orange);
    auto* panel = new Panel(g->LoadBitmap("AdvatekWhiteOrange.png"), g->LoadBitmap("AdvatekColour.png"));
    g->AttachControl(panel, panelTag);
    g->AttachControl(new ThemeSwitch(*panel), themeTag);
    g->AttachControl(new LanguageButton(*panel), languageTag);
    const auto& muted = panel->colors().muted;
    const auto& ink = panel->colors().ink;
    auto text = [g](int tag, IRECT box, IText style) {
      g->AttachControl(new Label(box, style), tag);
    };
    g->AttachControl(new OutputBadge(), stateTag);
    text(connectionTag, {160,60,618,83}, type(13,muted,EAlign::Far));
    text(snapshotTag, {22,123,618,151}, type(14,muted));
    text(hintTag, {180,282,618,309}, type(14,muted,EAlign::Far));
    g->AttachControl(new OutputLabel({22,363,618,390}, type(15,ink)), messageTag);
    auto add = [g,panel](int tag, IRECT box, Key key, ButtonStyle style, Button::Action action) {
      auto* control = new Button(box, panel->t(key), style, std::move(action));
      g->AttachControl(control, tag);
      return control;
    };
    add(deviceTag, {22,84,295,122}, Key::choose, ButtonStyle::choice, [this](Button& b) {
      auto status = engine_.status();
      Button::Choices labels;
      int current = -1;
      for (const auto& device : status.devices) {
        if (device.mac == status.selection.device.mac) current = static_cast<int>(labels.size());
        labels.push_back(i18n::deviceLabel(panelFor(*GetUI()).locale, device));
      }
      b.present(std::move(labels), current, [this, devices = std::move(status.devices)](int i) {
        if (i < static_cast<int>(devices.size())) engine_.select(devices[i]);
      });
    });
    add(scanTag, {302,84,397,122}, Key::find, ButtonStyle::plain, [this](Button&) { engine_.scan(); });
    add(addressTag, {404,84,501,122}, Key::enterIp, ButtonStyle::plain, [this](Button& b) { b.editAddress(engine_); });
    add(connectTag, {508,84,618,122}, Key::connect, ButtonStyle::plain, [this](Button&) {
      const auto status = engine_.status();
      if (!status.report.needsPassword) engine_.connectPhysical();
      else if (auto password = promptOperatorPassword(panelFor(*GetUI()).locale)) {
        const auto selected = engine_.selection().device;
        if (selected.ip == status.selection.device.ip && selected.mac == status.selection.device.mac)
          engine_.connectPhysical(std::move(password));
      }
    });
    const auto mode = [this](OutputMode value) {
      return [this,value](Button&) { engine_.setMode(value); };
    };
    add(cueModeTag, {22,170,150,208}, Key::cueOnly, ButtonStyle::segment, mode(OutputMode::cue));
    add(bothModeTag, {155,170,326,208}, Key::both, ButtonStyle::segment, mode(OutputMode::both));
    add(levelModeTag, {331,170,486,208}, Key::levelOnly, ButtonStyle::segment, mode(OutputMode::intensity));
    add(colourModeTag, {491,170,618,208}, Key::colour, ButtonStyle::segment, mode(OutputMode::colour));
    g->AttachControl(new Channel(286, red, "Red"), redTag);
    g->AttachControl(new Channel(358, green, "Green"), greenTag);
    g->AttachControl(new Channel(430, blue, "Blue"), blueTag);
    g->AttachControl(new Channel(286, white, "White"), whiteTag);
    g->AttachControl(new Channel(358, extra, "Extra"), extraTag);
    for (int i = 0; i < pixlite::DevicePalette::capacity; ++i) {
      g->AttachControl(new Swatch([this](Button& button) {
        const auto value = static_cast<Swatch&>(button).value();
        const auto status = engine_.status(false);
        ++swatchRevision_;
        for (unsigned ch = 0; ch < status.palette.channels; ++ch) {
          const double normalized = value[ch] / 65535.;
          BeginInformHostOfParamChangeFromUI(red + ch);
          SendParameterValueFromUI(red + ch, normalized);
          EndInformHostOfParamChangeFromUI(red + ch);
          GetUI()->GetControlWithTag(redTag + ch)->SetValueFromDelegate(normalized);
        }
        if (status.acceptedColour)
          engine_.applyColour(value, toLevel(GetParam(intensity)->Value()));
        ++swatchRevision_;
      }), swatchTag + i);
    }
#if PLUG_DOES_MIDI_IN
    g->AttachControl(new SceneClip(engine_), clipTag);
#endif
    add(cueTag, {22,238,366,277}, Key::chooseCue, ButtonStyle::choice, [this](Button& b) {
      auto status = engine_.status();
      Button::Choices labels;
      int current = -1;
      for (const auto& file : status.cues) {
        if (file == status.selection.cue) current = static_cast<int>(labels.size());
        labels.push_back(file);
      }
      b.present(std::move(labels), current, [this, cues = std::move(status.cues)](int i) {
        if (i < static_cast<int>(cues.size())) engine_.setCue(cues[i]);
      });
    });
    add(repeatTag, {374,238,494,277}, Key::loop, ButtonStyle::choice, [this](Button& b) {
      auto playback = engine_.selection().playback;
      const auto& ui = panelFor(*GetUI());
      b.present({ui.t(Key::loop), ui.t(Key::once)}, playback.once, [this,playback](int index) mutable {
        playback.once = index == 1;
        engine_.setPlayback(playback);
      });
    });
    add(fadeTag, {502,238,618,277}, Key::cut, ButtonStyle::choice, [this](Button& b) {
      const auto selection = engine_.selection();
      auto playback = selection.playback;
      const bool colour = selection.mode == OutputMode::colour;
      auto it = std::find(std::begin(fadeTimes), std::end(fadeTimes),
                          colour ? selection.colourFadeMs : playback.fadeMs);
      Button::Choices times;
      for (int i = 0; i < static_cast<int>(std::size(fadeTimes)); ++i)
        times.emplace_back(panelFor(*GetUI()).fade(i));
      b.present(std::move(times),
                static_cast<int>(it - fadeTimes), [this,playback,colour](int index) mutable {
        if (index >= static_cast<int>(std::size(fadeTimes))) return;
        if (colour) return engine_.setColourFade(fadeTimes[index]);
        playback.fadeMs = fadeTimes[index];
        engine_.setPlayback(playback);
      });
    });
    g->AttachControl(new IntensityFader(intensity), levelTag);
    add(armTag, {22,391,311,430}, Key::arm, ButtonStyle::arm, [this](Button&) {
      if (engine_.automation.armed()) engine_.disarm();
      else engine_.arm();
    });
    add(playTag, {319,391,618,430}, Key::play, ButtonStyle::play, [this](Button&) {
      if (engine_.selection().mode == OutputMode::colour)
        engine_.applyColour(currentColour(), toLevel(GetParam(intensity)->Value()));
      else engine_.playNow();
    });
    g->AttachControl(new ChoiceMenu(), menuTag);
    OnIdle();
  };
}
#endif

void PixLiteSHOWTimeDAWPlugin::OnIdle() {
#if IPLUG_EDITOR
  auto* g = GetUI();
  if (!g || !g->GetControlWithTag(playTag)) return;
  auto& ui = panelFor(*g);
  const auto t = [&ui](Key key) { return ui.t(key); };
  ui.refreshLanguage();
  const auto s = engine_.status(false);
  const auto& sel = s.selection;
  const bool mock = sel.device.mock;
  const bool target = mock || !sel.device.ip.empty();
  const bool connected = mock || s.physicalConnected;
  const bool editable = !s.armed && !s.scanning && !s.readingStatistics;
  const bool cue = playsFiles(sel.mode);
  const bool colour = sel.mode == OutputMode::colour;
  const auto& palette = s.palette;
  const auto targetColour = palette.output(currentColour());
  ui.preview(colour, targetColour, palette.channels, palette.count > 0);
  auto show = [g](int tag, bool visible) {
    auto* control = g->GetControlWithTag(tag);
    if (control->IsHidden() == visible) control->Hide(!visible);
  };
  show(cueTag, !colour);
  show(repeatTag, !colour);
  auto place = [&](IControl* control, IRECT bounds) {
    const auto box = mirror(bounds, ui.rtl());
    if (control->GetRECT() != box) control->SetTargetAndDrawRECTs(box);
  };
  // Keep the adjacent channel and preset hit targets clear of OS tooltip windows.
  auto* focus = g->GetKeyboardFocus();
  std::string help;
  auto describe = [&](IControl* control, const char* description) {
    if (control->GetMouseIsOver() || (help.empty() && control == focus)) help = description;
  };
  for (unsigned i = 0; i < 5; ++i) {
    const bool visible = colour && i < palette.channels;
    show(redTag+i, visible);
    if (!visible) continue;
    auto* channel = g->GetControlWithTag(redTag+i);
    place(channel, channelBox(i, palette.channels));
    describe(channel, t(Key::rgbHelp));
  }
  const int count = palette.count ? palette.count : static_cast<int>(std::size(swatches));
  const float step = 256.f / std::max(8, count);
  for (int i = 0; i < pixlite::DevicePalette::capacity; ++i) {
    const bool visible = colour && palette.channels && i < count;
    show(swatchTag+i, visible);
    if (!visible) continue;
    auto* swatch = static_cast<Swatch*>(g->GetControlWithTag(swatchTag+i));
    const float x = 22.f + step*i;
    place(swatch, {x,238,x+step,277});
    const auto value = palette.count ? palette.values[i] : swatches[i].value;
    std::string label = palette.count ? std::string(t(Key::presets)) + " " + std::to_string(i+1) : t(swatches[i].name);
    if (palette.count) {
      for (unsigned ch = 0; ch < palette.channels; ++ch)
        label += std::string("  ") + "RGBWX"[ch] + " " +
                 std::to_string(palette.highResolution ? value[ch] : pixlite::byteValue(value[ch]));
    }
    swatch->display(value, value == targetColour, label);
    describe(swatch, label.c_str());
  }
  const bool level = sel.mode != OutputMode::cue;
  const bool manual = engine_.automation.manualAllowed();
  auto set = [g](int tag, const std::string& label, bool enabled, bool selected = false) {
    static_cast<Button*>(g->GetControlWithTag(tag))->update(label, enabled, selected);
  };
  auto text = [g](int tag, const std::string& value, bool warning = false) {
    static_cast<Label*>(g->GetControlWithTag(tag))->update(value, warning);
  };
  set(deviceTag, target ? i18n::deviceLabel(ui.locale, sel.device) : t(Key::choose), editable, s.armed);
  set(scanTag, t(s.scanning ? Key::finding : Key::find), editable);
  set(addressTag, t(Key::enterIp), editable);
  set(connectTag, t(s.readingStatistics ? Key::checking : s.report.needsPassword ? Key::signIn :
      connected && !mock ? Key::refresh : Key::connect), editable && target && !mock);
  set(cueModeTag, t(Key::cueOnly), editable, !level);
  set(bothModeTag, t(Key::both), editable, cue && level);
  set(levelModeTag, t(Key::levelOnly), editable, sel.mode == OutputMode::intensity);
  set(colourModeTag, t(Key::colour), editable, colour);
#if PLUG_DOES_MIDI_IN
  const bool drag = editable && cue && s.canArm;
  show(clipTag, drag);
  place(g->GetControlWithTag(cueTag), {22,238,drag ? 285.f : 366.f,277});
  if (drag) {
    auto* handle = g->GetControlWithTag(clipTag);
    place(handle, {289,238,366,277});
    handle->SetAccessibleLabel(t(Key::dragScene));
    describe(handle, t(Key::dragScene));
  }
#endif
  const auto& file = s.armed && !s.acceptedFile.empty() ? s.acceptedFile : sel.cue;
  set(cueTag, !cue ? t(Key::noCue) : file.empty() ? t(Key::chooseCue) : file,
      editable && cue && s.hasMedia, s.armed && cue);
  set(repeatTag, t(sel.playback.once ? Key::once : Key::loop), editable && cue, s.armed && cue);
  auto fade = std::find(std::begin(fadeTimes), std::end(fadeTimes), colour ? sel.colourFadeMs : sel.playback.fadeMs);
  set(fadeTag, ui.fade(static_cast<int>(fade-fadeTimes)), colour || (editable && cue), s.armed && cue);
  auto* fader = g->GetControlWithTag(levelTag);
  if (fader->IsDisabled() == level) fader->SetDisabled(!level);
  set(armTag, t(s.armed ? Key::disarm : mock ? Key::armMock : Key::arm),
      s.armed || (editable && s.canArm), s.armed);
  set(playTag, t(colour ? Key::apply : Key::play), (colour ? s.armed : s.canPlay) && manual);
  static_cast<OutputBadge*>(g->GetControlWithTag(stateTag))->display(ui, s.armed, manual);
  const auto& fw = sel.device.firmware;
  text(connectionTag, mock ? t(Key::mock) : s.physicalConnected ?
      std::string("API v1.10   /   ") + t(Key::firmware) + " " + (fw.empty() ? t(Key::unknown) : fw) :
      t(s.readingStatistics ? Key::connecting : target ? Key::disconnected : Key::none));
  text(snapshotTag, i18n::snapshot(ui.locale, s));
  const auto hint = colour && palette.channels > 3
      ? (palette.channels == 4 ? "Red / Green / Blue / White / Intensity"
                               : "Red / Green / Blue / White / Extra (X) / Intensity")
      : t(colour ? Key::rgbHint : !level ? Key::cueHint : s.armed ? Key::levelHint : Key::levelStart);
  if (level) describe(fader, t(Key::levelHint));
  if (editable) {
    describe(g->GetControlWithTag(scanTag), t(Key::scanHelp));
    describe(g->GetControlWithTag(colourModeTag), t(Key::takeover));
  }
  if (s.armed) describe(g->GetControlWithTag(armTag), t(Key::armHelp));
  text(hintTag, help.empty() ? hint : help);
  static_cast<OutputLabel*>(g->GetControlWithTag(messageTag))->display(ui.locale, s, manual);
#endif
}
