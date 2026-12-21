#include "TestSupport.h"
#include "automation/SceneMidi.h"
#include "playback/CueEngine.h"

#include <chrono>
#include <string_view>

using namespace pixlite;
using namespace std::chrono_literals;

void automationTest() {
  const auto midi = sceneMidi(44);
  require(midi[21] == midi.size() - 22 && midi[24] == 44 && midi[28] == 44 &&
          midi[23] == 0x90 && midi[27] == 0x80, "Invalid scene MIDI file");
  Automation clips;
  clips.setArmed(true, 2);
  auto clip = [&](int time, unsigned slot, bool trigger = false, bool offline = false) {
    clips.observe({true, offline, false, double(time), 64}, trigger, 44, {}, false, slot);
  };
  unsigned slot = 99;
  clip(0, 1);
  require(!clips.takeTrigger(), "Chased clip at start");
  clip(64, 2);
  require(clips.cuePending() && clips.takeTrigger(nullptr, &slot) && slot == 2 &&
          !clips.cuePending() && clips.takeIntensity() == 44, "Scene identity or level lost");
  clip(128, 3);
  require(!clips.takeTrigger(), "Unmapped clip");
  clip(192, 3, true);
  require(clips.takeTrigger(nullptr, &slot) && slot == 0, "Unmapped clip suppressed Trigger");
  clip(256, 1);
  clip(512, 2);
  require(!clips.takeTrigger(), "Chased clip at seek");
  clip(576, 1, false, true);
  require(!clips.takeTrigger(), "Offline clip");
  clips.setArmed(false);
  clip(640, 1);
  require(!clips.takeTrigger(), "Disarmed clip");
  Automation automation;
  auto block = [&](double position, bool trigger, unsigned level = 255,
                   bool running = true, bool offline = false, bool bypassed = false) {
    automation.observe({running, offline, bypassed, position, 64}, trigger, level);
  };

  block(0, false);
  block(64, true);
  require(!automation.takeTrigger() && !automation.takeIntensity(), "Disarmed writes");
  automation.setArmed(true);
  block(128, true);
  require(!automation.takeTrigger(), "Restore or start at high fired");
  block(192, false, 87);
  block(256, true, 163);
  require(automation.takeTrigger(), "Expected one rising edge");
  require(automation.takeIntensity() == 163, "Intensity did not coalesce");
  block(320, true);
  require(!automation.takeTrigger(), "Sustained trigger fired again");
  block(384, false);
  block(448, true);
  block(1000, true);
  require(!automation.takeTrigger(), "Seek fired or retained stale cue");
  block(1064, false);
  block(1128, true);
  require(automation.takeTrigger(), "Edge after seek failed");

  block(1192, false);
  block(1256, true);
  block(1320, true, 200, false);
  require(!automation.takeTrigger() && !automation.takeIntensity(), "Stop retained pending writes");
  automation.manualIntensity(0);
  require(automation.takeIntensity() == 0, "Manual stopped intensity failed");

  block(0, false, 100, true, true);
  block(64, true, 100, true, true);
  automation.manualIntensity(123);
  require(!automation.takeTrigger() && !automation.takeIntensity(), "Offline writes");
  block(128, false);
  block(192, true);
  automation.invalidate(true);
  require(!automation.takeTrigger() && !automation.takeIntensity(), "Bypass retained pending writes");
  block(256, true);
  require(!automation.takeTrigger(), "Re-enable fired high trigger");
  block(320, false);
  block(384, true);
  automation.setArmed(false);
  automation.setArmed(true);
  require(!automation.takeTrigger() && !automation.takeIntensity(), "Old arm events survived re-arm");

  double position = 0;
  for (int i = 0; i < 100; ++i) {
    block(position, false);
    block(position += 64, true);
    require(automation.takeTrigger() && !automation.takeTrigger(), "Missed or duplicate mock trigger");
    position += 64;
  }
}
