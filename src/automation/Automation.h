#pragma once

#include "api/Controller.h"
#include <atomic>
#include <chrono>

namespace pixlite {

struct Transport {
  bool running;
  bool offline;
  bool bypassed;
  double samplePosition;
  int frames;
};

class Automation {
public:
  explicit Automation() = default;
  void setArmed(bool armed, unsigned clips = 0);
  bool armed() const;
  void observe(Transport transport, bool trigger, unsigned intensity, std::optional<Colour> colour = {}, bool colourActive = false,
               unsigned sceneSlot = 0);
  void invalidate(bool blockManual);
  void manualIntensity(unsigned intensity);
  bool takeTrigger(std::uint64_t* stamp = nullptr, unsigned* sceneSlot = nullptr);
  std::optional<unsigned> takeIntensity(bool* fromTimeline = nullptr, std::uint64_t* stamp = nullptr);
  std::optional<Colour> takeColour(std::uint64_t stamp, std::uint64_t* gate = nullptr);
  void yieldColour() { colourGate_.fetch_and(~std::uint64_t{1}); }
  bool colourCurrent(std::uint64_t gate) const { return (gate & 1) && gate == colourGate_.load(); }
  bool cuePending() const { return (cue_.load() >> 8) == writeStamp() && armed(); }
  bool manualAllowed() const;
  std::uint64_t writeStamp() const;
  bool timelineRecent() const;

private:
  static_assert(std::atomic<std::uint64_t>::is_always_lock_free &&
                std::atomic<std::int64_t>::is_always_lock_free);
  std::atomic<std::uint64_t> arm_{0}, playback_{0};
  std::atomic<std::uint64_t> cue_{0}, level_{0}, manual_{0};
  // Single audio producer. The engine serializes readers under its existing mutex.
  std::atomic<std::uint64_t> colourSequence_{0}, colourStamp_{0};
  std::array<std::atomic<std::uint16_t>, 5> channels_{};
  static_assert(std::atomic<std::uint16_t>::is_always_lock_free);
  std::atomic<std::uint64_t> colourGate_{0}, sampleGate_{0};
  bool previousActive_ = false;
  std::uint64_t consumedColour_ = 0;
  std::atomic<unsigned> clipCount_{0};
  std::atomic<bool> manualAllowed_{true};
  std::atomic<bool> reset_{true};
  std::atomic<std::int64_t> lastTimelineBlock_{0};
  std::uint64_t previousArm_ = 0;
  bool running_ = false;
  bool trigger_ = false;
  double nextSample_ = 0;
};

struct ColourRamp {
  using Clock = std::chrono::steady_clock;
  Colour from{}, to{};
  Clock::time_point start{};
  unsigned durationMs = 0;
  Colour at(Clock::time_point now) const;
};

} // namespace pixlite
