#pragma once

#include "automation/Automation.h"
#include "api/Controller.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>

namespace pixlite {

enum class OutputMode { cue, both, intensity, colour };

constexpr bool playsFiles(OutputMode mode) {
  return mode == OutputMode::cue || mode == OutputMode::both;
}

inline constexpr unsigned firstClipNote = 36;
inline constexpr unsigned maxSceneClips = 64;

struct Selection {
  Device device;
  std::string cue;
  OutputMode mode = OutputMode::cue;
  Playback playback;
  unsigned colourFadeMs = 500;
  // Append only. A refreshed or reordered SD card must never retarget a clip.
  std::vector<std::string> clipFiles;
};

struct Discovery {
  size_t count = 0;
  bool unavailable = false;
};

int mockIndex(const Device& device);

struct Status {
  DevicePalette palette{3};
  Selection selection;
  std::vector<Device> devices;
  std::vector<std::string> cues;
  bool scanning = false;
  bool armed = false;
  ControllerReport report;
  bool readingStatistics = false;
  bool physicalConnected = false;
  bool canArm = false;
  bool canPlay = false;
  bool hasMedia = false;
  std::optional<Discovery> discovery;
  bool targetBusy = false;
  unsigned acceptedCues = 0;
  std::string acceptedFile;
  std::optional<unsigned> acceptedLevel;
  std::optional<Colour> acceptedColour;
};

class CueEngine {
public:
  explicit CueEngine(StatisticsExchange exchange = statisticsHttp);
  ~CueEngine();

  Automation automation;
  void scan();
  void select(Device device);
  bool manualIp(std::string ip);
  void setCue(std::string cue);
  std::optional<unsigned> bindClip(const std::string& file);
  void setMode(OutputMode mode);
  void setPlayback(Playback playback);
  void setColourFade(unsigned ms);
  void applyColour(Colour colour, unsigned intensity);
  void restore(Selection selection);
  Selection selection() const;
  Status status(bool includeLists = true) const;
  bool arm();
  void disarm();
  void playNow();
  void connectPhysical(std::optional<std::string> password = {});

private:
  void run();
  void releaseLocked();
  void clearStatisticsLocked();

  mutable std::mutex mutex_;
  std::condition_variable wake_;
  Selection selected_;
  std::vector<Device> devices_;
  std::optional<Discovery> discoveryStatus_;
  bool scanning_ = false;
  bool scanRequested_ = false;
  bool playRequested_ = false;
  bool targetBusy_ = false;
  std::optional<unsigned> lastLevel_;
  unsigned acceptedCues_ = 0;
  std::string acceptedFile_;
  std::optional<Colour> lastColour_;
  std::optional<ColourRamp> ramp_;
  std::uint64_t lastGate_ = 0;
  std::uint64_t rampStamp_ = 0;
  std::atomic<std::uint64_t> colourRevision_{0};
  std::size_t selectionRevision_ = 0;
  bool statisticsPending_ = false;
  bool readingStatistics_ = false;
  ControllerReport report_;
  std::optional<std::string> statisticsPassword_;
  std::shared_ptr<const PhysicalSession> physicalSession_;
  std::shared_ptr<const std::string> physicalLease_;
  StatisticsExchange exchange_;
  std::atomic<bool> stopping_{false};
  std::thread worker_;
};

}
