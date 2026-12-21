#include "automation/Automation.h"
#include <algorithm>
#include <cmath>

namespace pixlite {
namespace {
constexpr unsigned levelBits = 9; // 0 is empty, 1..256 encode 0..255.
// Retain the existing 20-bit playback and arm generations.
constexpr unsigned playbackBits = 20;
constexpr auto playbackMask = (std::uint64_t{1} << playbackBits) - 1;
constexpr auto levelMask = (std::uint64_t{1} << levelBits) - 1;
constexpr auto armMask = (std::uint64_t{1} << (20)) - 1;
constexpr auto timelineTimeout = std::chrono::milliseconds(500);

std::int64_t clockMillis() {
  using namespace std::chrono;
  return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
} // namespace

Colour ColourRamp::at(Clock::time_point now) const {
  if (!durationMs) return to;
  const auto elapsed = std::chrono::duration<double, std::milli>(now - start).count();
  const double t = std::clamp(elapsed / durationMs, 0., 1.);
  Colour value{};
  for (size_t i = 0; i < value.size(); ++i)
    value[i] = static_cast<std::uint16_t>(std::lround(from[i] + (to[i] - from[i]) * t));
  return value;
}

void Automation::setArmed(bool armed, unsigned clips) {
  clipCount_.store(armed ? clips : 0u);
  auto state = arm_.load();
  for (;;) {
    const auto next = ((state + 2) & armMask & ~std::uint64_t{1}) | (armed ? 1 : 0);
    if (arm_.compare_exchange_weak(state, next)) return;
  }
}

bool Automation::armed() const { return (arm_.load() & 1) != 0; }
bool Automation::manualAllowed() const { return manualAllowed_.load(); }
std::uint64_t Automation::writeStamp() const {
  return (arm_.load() << playbackBits) | (playback_.load() & playbackMask);
}

bool Automation::timelineRecent() const {
  const auto lastBlock = lastTimelineBlock_.load();
  return lastBlock && clockMillis() - lastBlock < timelineTimeout.count();
}

void Automation::invalidate(bool blockManual) {
  manualAllowed_.store(!blockManual);
  reset_.store(true);
  playback_.fetch_add(1);
  manual_.store(0);
}

void Automation::observe(Transport transport, bool trigger, unsigned intensity, std::optional<Colour> colour, bool colourActive, unsigned sceneSlot) {
  const auto arm = arm_.load();
  const bool canWrite = !transport.offline && !transport.bypassed;
  const bool wasAllowed = manualAllowed_.exchange(canWrite);
  const bool active = canWrite && transport.running && (arm & 1) &&
                      transport.frames > 0 && std::isfinite(transport.samplePosition);
  const bool reset = reset_.exchange(false);
  const bool baseline = reset || !running_ || !active || arm != previousArm_ ||
                        std::abs(transport.samplePosition - nextSample_) > 0.5;
  if (baseline && (active || running_ || (wasAllowed && !canWrite)))
    playback_.fetch_add(1);
  // A held lane at start, seek or loop never takes over a running look.
  if (baseline || !colourActive) {
    if (previousActive_) yieldColour();
  } else if (!previousActive_) {
    colourGate_.fetch_add(1);
  }
  previousActive_ = colourActive;
  running_ = active;
  previousArm_ = arm;
  nextSample_ = transport.samplePosition + transport.frames;
  if (active) {
    lastTimelineBlock_.store(clockMillis());
    const auto stamp = (arm << playbackBits) | (playback_.load() & playbackMask);
    // Keep the clip identity and transport generation in one lock-free event.
    // Slot zero is the existing Trigger automation and uses the selected file.
    if (sceneSlot > clipCount_.load()) sceneSlot = 0;
    if (!baseline && (sceneSlot || (trigger && !trigger_)))
      cue_.store((stamp << 8) | (sceneSlot & 255u));
    const auto gate = colourGate_.load();
    if (colour && (gate & 1)) {
      // Odd while writing. Never spin or allocate on the audio thread.
      ++colourSequence_;
      for (size_t i = 0; i < colour->size(); ++i) channels_[i].store((*colour)[i]);
      sampleGate_.store(gate);
      colourStamp_.store(stamp);
      ++colourSequence_;
    }
    level_.store((stamp << levelBits) | (std::min(intensity, 255u) + 1));
  }
  trigger_ = trigger;
}

std::optional<Colour> Automation::takeColour(std::uint64_t stamp, std::uint64_t* gate) {
  const auto sequence = colourSequence_.load();
  if ((sequence & 1) || sequence == consumedColour_) return {};
  Colour value{};
  for (size_t i = 0; i < value.size(); ++i) value[i] = channels_[i].load();
  const auto token = sampleGate_.load();
  const auto produced = colourStamp_.load();
  if (sequence != colourSequence_.load()) return {}; // retry on the next worker tick
  consumedColour_ = sequence;
  if (!colourCurrent(token) || produced != stamp || !armed() || !manualAllowed() ||
      stamp != writeStamp() || !timelineRecent()) return {};
  if (gate) *gate = token;
  return value;
}

void Automation::manualIntensity(unsigned intensity) {
  const auto arm = arm_.load();
  if ((arm & 1) && manualAllowed())
    manual_.store((arm << levelBits) | (std::min(intensity, 255u) + 1));
}

bool Automation::takeTrigger(std::uint64_t* stamp, unsigned* sceneSlot) {
  const auto event = cue_.exchange(0);
  if (!event || !armed() || !manualAllowed() || (event >> 8) != writeStamp()) return false;
  if (stamp) *stamp = event >> 8;
  if (sceneSlot) *sceneSlot = static_cast<unsigned>(event & 255u);
  return true;
}

std::optional<unsigned> Automation::takeIntensity(bool* fromTimeline, std::uint64_t* stamp) {
  if (fromTimeline) *fromTimeline = false;
  const auto manual = manual_.exchange(0);
  const auto level = level_.exchange(0);
  const auto current = writeStamp();
  const auto arm = current >> playbackBits;
  if (!(arm & 1) || !manualAllowed()) return {};
  if (level && (level >> levelBits) == current) {
    if (fromTimeline) *fromTimeline = true;
    if (stamp) *stamp = current;
    return static_cast<unsigned>((level & levelMask) - 1);
  }
  if (manual && (manual >> levelBits) == arm) {
    if (stamp) *stamp = current;
    return static_cast<unsigned>((manual & levelMask) - 1);
  }
  return {};
}

} // namespace pixlite
