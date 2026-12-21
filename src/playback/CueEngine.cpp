#include "playback/CueEngine.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

namespace pixlite {
namespace {

const std::vector<Device> mockDevices{
    {"020000000001", {}, "Stage left", "Simulated 4.0.0", true},
    {"020000000002", {}, "Stage right", "Simulated 4.0.0", true}};
const std::vector<std::string> mockCues{"Intro.scn", "Chorus.pl"};

struct MockState {
  std::mutex mutex;
  std::array<const CueEngine*, 2> owners{};
};

MockState& mockState() {
  static MockState state;
  return state;
}

bool hasCue(const Selection& selection, const std::vector<std::string>& cues) {
  return std::find(cues.begin(), cues.end(), selection.cue) != cues.end();
}

bool ready(const Selection& selection, const std::vector<std::string>& cues) {
  return !playsFiles(selection.mode) || hasCue(selection, cues);
}

std::shared_ptr<const std::string> acquirePhysicalLease(const std::string& mac) {
  static std::mutex mutex;
  static std::map<std::string, std::weak_ptr<const std::string>> leases;
  std::lock_guard lock(mutex);
  for (auto item = leases.begin(); item != leases.end();) {
    if (item->second.expired()) item = leases.erase(item);
    else ++item;
  }
  if (leases.find(mac) != leases.end()) return {};
  auto lease = std::make_shared<const std::string>(mac);
  leases.emplace(mac, lease);
  return lease;
}

}

int mockIndex(const Device& device) {
  if (device.mock && device.mac == mockDevices[0].mac) return 0;
  if (device.mock && device.mac == mockDevices[1].mac) return 1;
  return -1;
}

CueEngine::CueEngine(StatisticsExchange exchange)
    : devices_(mockDevices), exchange_(std::move(exchange)), worker_([this] { run(); }) {}

CueEngine::~CueEngine() {
  {
    std::lock_guard lock(mutex_);
    stopping_.store(true);
  }
  wake_.notify_one();
  worker_.join();
  disarm();
}

void CueEngine::scan() {
  std::lock_guard lock(mutex_);
  if (scanning_ || readingStatistics_) return;
  releaseLocked();
  scanning_ = true;
  scanRequested_ = true;
  wake_.notify_one();
}

void CueEngine::select(Device device) {
  std::lock_guard lock(mutex_);
  releaseLocked();
  targetBusy_ = false;
  if (device.mac.empty() || device.mac != selected_.device.mac) selected_.clipFiles.clear();
  selected_.device = std::move(device);
  selected_.cue.clear();
  clearStatisticsLocked();
}

bool CueEngine::manualIp(std::string ip) {
  if (!validIPv4(ip)) return false;
  select(Device{{}, std::move(ip), {}, {}});
  return true;
}

void CueEngine::setCue(std::string cue) {
  std::lock_guard lock(mutex_);
  releaseLocked();
  targetBusy_ = false;
  selected_.cue = std::move(cue);
}

std::optional<unsigned> CueEngine::bindClip(const std::string& file) {
  std::lock_guard lock(mutex_);
  const auto* cues = mockIndex(selected_.device) >= 0 ? &mockCues :
                     physicalSession_ ? &physicalSession_->cues : nullptr;
  if (automation.armed() || !playsFiles(selected_.mode) || !cues ||
      file != selected_.cue || !hasCue(selected_, *cues)) return {};
  auto& bank = selected_.clipFiles;
  const auto it = std::find(bank.begin(), bank.end(), file);
  if (it != bank.end()) return firstClipNote + static_cast<unsigned>(it - bank.begin());
  if (bank.size() >= maxSceneClips) return {};
  bank.push_back(file);
  return firstClipNote + static_cast<unsigned>(bank.size() - 1);
}

void CueEngine::setMode(OutputMode mode) {
  std::lock_guard lock(mutex_);
  if (selected_.mode == mode) return;
  releaseLocked();
  targetBusy_ = false;
  selected_.mode = mode;
}

void CueEngine::setPlayback(Playback playback) {
  std::lock_guard lock(mutex_);
  releaseLocked();
  targetBusy_ = false;
  selected_.playback = playback;
}

void CueEngine::setColourFade(unsigned ms) {
  std::lock_guard lock(mutex_);
  selected_.colourFadeMs = ms;
}

void CueEngine::applyColour(Colour colour, unsigned intensity) {
  std::lock_guard lock(mutex_);
  if (selected_.mode != OutputMode::colour || !automation.armed() || !automation.manualAllowed()) return;
  if (physicalSession_) colour = physicalSession_->palette.output(colour);
  // A deliberate reapply is an explicit takeover even when the values match.
  if (lastColour_ == colour || !selected_.colourFadeMs) lastColour_.reset();
  ++colourRevision_;
  rampStamp_ = automation.writeStamp();
  automation.takeColour(rampStamp_);
  automation.manualIntensity(intensity);
  ramp_ = ColourRamp{lastColour_.value_or(colour), colour, ColourRamp::Clock::now(),
                     lastColour_ ? selected_.colourFadeMs : 0};
}

void CueEngine::restore(Selection selection) {
  std::lock_guard lock(mutex_);
  releaseLocked();
  targetBusy_ = false;
  const auto index = mockIndex(selection.device);
  if (index >= 0) selection.device = mockDevices[index];
  selected_ = std::move(selection);
  clearStatisticsLocked();
}

Selection CueEngine::selection() const {
  std::lock_guard lock(mutex_);
  return selected_;
}

Status CueEngine::status(bool includeLists) const {
  std::lock_guard lock(mutex_);
  // The editor polls for status. Copy discovery and media lists only when opening menus.
  Status result;
  result.selection = selected_;
  result.scanning = scanning_;
  result.armed = automation.armed();
  result.readingStatistics = readingStatistics_;
  result.physicalConnected = static_cast<bool>(physicalSession_);
  if (physicalSession_) result.palette = physicalSession_->palette;
  result.report = report_;
  result.discovery = discoveryStatus_;
  result.targetBusy = targetBusy_;
  result.acceptedCues = acceptedCues_;
  result.acceptedFile = acceptedFile_;
  result.acceptedLevel = lastLevel_;
  result.acceptedColour = lastColour_;
  if (includeLists) result.devices = devices_;
  const auto* cues = mockIndex(selected_.device) >= 0 ? &mockCues :
                     physicalSession_ ? &physicalSession_->cues : nullptr;
  if (cues) {
    result.hasMedia = !cues->empty();
    if (includeLists) result.cues = *cues;
    result.canArm = (selected_.mode != OutputMode::colour || result.palette.channels) &&
                    !scanning_ && !readingStatistics_ && ready(selected_, *cues);
    result.canPlay = result.armed && result.canArm && playsFiles(selected_.mode);
  }
  return result;
}

bool CueEngine::arm() {
  std::lock_guard lock(mutex_);
  if (automation.armed()) return true;
  const auto index = mockIndex(selected_.device);
  if (scanning_ || readingStatistics_) return false;
  if (index < 0) {
    if (!physicalSession_ || !ready(selected_, physicalSession_->cues)) return false;
    if (selected_.mode == OutputMode::colour && !physicalSession_->palette.channels) return false;
    physicalLease_ = acquirePhysicalLease(physicalSession_->mac);
    targetBusy_ = !physicalLease_;
    if (targetBusy_) return false;
    automation.setArmed(true, static_cast<unsigned>(selected_.clipFiles.size()));
    wake_.notify_one();
    return true;
  }
  if (!ready(selected_, mockCues)) return false;
  auto& shared = mockState();
  std::lock_guard sharedLock(shared.mutex);
  auto& owner = shared.owners[index];
  targetBusy_ = owner && owner != this;
  if (targetBusy_) return false;
  owner = this;
  automation.setArmed(true, static_cast<unsigned>(selected_.clipFiles.size()));
  wake_.notify_one();
  return true;
}

void CueEngine::releaseLocked() {
  automation.setArmed(false);
  playRequested_ = false;
  lastLevel_.reset();
  lastGate_ = 0;
  lastColour_.reset();
  ramp_.reset();
  ++colourRevision_;
  acceptedCues_ = 0;
  acceptedFile_.clear();
  physicalLease_.reset();
  const auto index = mockIndex(selected_.device);
  if (index < 0) return;
  auto& shared = mockState();
  std::lock_guard sharedLock(shared.mutex);
  auto& owner = shared.owners[index];
  if (owner == this) owner = nullptr;
}

void CueEngine::disarm() {
  std::lock_guard lock(mutex_);
  releaseLocked();
  targetBusy_ = false;
}

void CueEngine::playNow() {
  std::lock_guard lock(mutex_);
  if (playsFiles(selected_.mode) && automation.armed() && automation.manualAllowed())
    playRequested_ = true;
}

void CueEngine::clearStatisticsLocked() {
  ++selectionRevision_;
  report_ = {};
  statisticsPending_ = false;
  readingStatistics_ = false;
  statisticsPassword_.reset();
  physicalSession_.reset();
}

void CueEngine::connectPhysical(std::optional<std::string> password) {
  std::lock_guard lock(mutex_);
  if (scanning_ || readingStatistics_ || automation.armed() || selected_.device.mock ||
      !validIPv4(selected_.device.ip)) return;
  report_ = {};
  physicalSession_.reset();
  targetBusy_ = false;
  readingStatistics_ = true;
  statisticsPending_ = true;
  statisticsPassword_ = std::move(password);
  wake_.notify_one();
}

void CueEngine::run() {
  using namespace std::chrono;
  auto nextIntensity = steady_clock::now(), nextColour = nextIntensity;
  bool preferColour = false;
  while (!stopping_.load()) {
    bool scanPending = false;
    Device statisticsDevice;
    std::size_t statisticsRevision = 0;
    std::optional<std::string> password;
    std::shared_ptr<const PhysicalSession> physical;
    std::shared_ptr<const std::string> lease;
    std::string cue;
    Playback playback;
    std::optional<unsigned> level;
    std::optional<Colour> colour;
    std::uint64_t revision = 0;
    std::uint64_t commandStamp = 0;
    bool commandFromTimeline = false, continuing = false, mixed = false;
    std::uint64_t gate = 0;
    {
      std::unique_lock lock(mutex_);
      wake_.wait(lock, [this] {
        return stopping_.load() || scanRequested_ || statisticsPending_ || automation.armed();
      });
      if (stopping_.load()) return;
      scanPending = scanRequested_;
      scanRequested_ = false;
      if (statisticsPending_) {
        statisticsDevice = selected_.device;
        statisticsRevision = selectionRevision_;
        password = std::move(statisticsPassword_);
        statisticsPassword_.reset();
        statisticsPending_ = false;
      }
      const auto index = mockIndex(selected_.device);
      if (automation.armed() && (index >= 0 || (physicalSession_ && physicalLease_))) {
        const auto now = steady_clock::now();
        const auto mode = selected_.mode;
        unsigned slot = 0;
        bool triggered = automation.takeTrigger(&commandStamp, &slot);
        if (triggered && slot) {
          const auto& bank = selected_.clipFiles;
          const auto& files = index >= 0 ? mockCues : physicalSession_->cues;
          triggered = slot <= bank.size() &&
                      std::find(files.begin(), files.end(), bank[slot-1]) != files.end();
        }
        const bool requested = std::exchange(playRequested_, false) && automation.manualAllowed();
        if (playsFiles(mode) && (triggered || requested)) {
          // Cue wins a simultaneous colour edge. Held or moving lanes must
          // not reclaim the output until another explicit Off to On.
          automation.yieldColour();
          ramp_.reset();
          lastColour_.reset();
          lastGate_ = 0;
          cue = selected_.cue;
          if (requested && !acceptedFile_.empty()) cue = acceptedFile_;
          else if (triggered && slot && !requested) cue = selected_.clipFiles[slot-1];
          playback = selected_.playback;
          commandFromTimeline = !requested;
          if (requested) commandStamp = automation.writeStamp();
        } else {
          // One write per pass. Alternate when both lanes are due on a slow connection.
          auto sampleColour = [&] {
            // Wait for the starting level to be acknowledged before taking over playback.
            mixed = mode == OutputMode::both;
            if ((!mixed && mode != OutputMode::colour) || !lastLevel_ || now < nextColour ||
                (physicalSession_ && !physicalSession_->palette.channels)) return;
            commandFromTimeline = false;
            commandStamp = automation.writeStamp();
            revision = colourRevision_.load();
            if (ramp_ && (rampStamp_ != commandStamp || !automation.manualAllowed())) ramp_.reset();
            auto target = automation.takeColour(commandStamp, &gate);
            if (target && physicalSession_) target = physicalSession_->palette.output(*target);
            // The host echoes a clicked swatch as parameter values. Only a different
            // target takes over a manual fade. DAW curves already specify their timing.
            if (target && (!ramp_ || *target != ramp_->to)) {
              ramp_.reset();
              continuing = gate == lastGate_;
              colour = target;
              commandFromTimeline = true;
            } else if (ramp_) {
              gate = 0;
              continuing = lastColour_.has_value();
              colour = ramp_->at(now);
              if (*colour == ramp_->to) ramp_.reset();
            }
            if (colour && physicalSession_) colour = physicalSession_->palette.output(*colour);
            if (continuing && colour == lastColour_) colour.reset();
          };
          if (preferColour) sampleColour();
          if (!colour && mode != OutputMode::cue && now >= nextIntensity) {
            const auto latest = automation.takeIntensity(&commandFromTimeline, &commandStamp);
            if (latest != lastLevel_) level = latest;
          }
          if (!colour && !level && !preferColour) sampleColour();
          if (level) {
            nextIntensity = now + milliseconds(50);
            preferColour = true;
          } else if (colour) {
            nextColour = now + milliseconds(50);
            preferColour = false;
          }
        }
        if (index >= 0) {
          if (!cue.empty()) { ++acceptedCues_; acceptedFile_ = cue; }
          if (level) lastLevel_ = level;
          if (colour) { lastColour_ = colour; lastGate_ = gate; }
        } else if (!cue.empty() || level || colour) {
          physical = physicalSession_;
          lease = physicalLease_;
        }
      }
    }
    if (physical) {
      const auto current = [&] {
        return !stopping_.load() && automation.armed() && automation.manualAllowed() &&
               automation.writeStamp() == commandStamp &&
               (!colour || (colourRevision_.load() == revision && (!mixed || !automation.cuePending()) &&
                           (!gate || automation.colourCurrent(gate)))) &&
               (!commandFromTimeline || automation.timelineRecent());
      };
      const auto result = sendPhysicalCommand(*physical, cue, level, exchange_, current, playback, colour, continuing);
      std::lock_guard lock(mutex_);
      if (physical == physicalSession_ && result.error != ControllerError::none) {
        releaseLocked();
        physicalSession_.reset();
        report_ = {result.error, physical->secure, true};
      } else if (lease == physicalLease_ && result.superseded && current()) {
        // Another playback command or Live took control. Keep intensity armed.
        automation.yieldColour();
        ramp_.reset();
        lastColour_.reset();
        lastGate_ = 0;
      } else if (lease == physicalLease_ && result.accepted) {
        if (level) lastLevel_ = level;
        else if (colour) {
          lastColour_ = colour;
          lastGate_ = gate;
          // A new swatch may have arrived after the HTTP write left this process.
          // Its starting point is now the newly acknowledged frame.
          if (ramp_ && colourRevision_.load() != revision) {
            ramp_->from = *colour;
            ramp_->start = steady_clock::now();
            ramp_->durationMs = selected_.colourFadeMs;
          }
        } else { ++acceptedCues_; acceptedFile_ = cue; }
      }
    }
    if (!statisticsDevice.ip.empty()) {
      auto readout = readStatistics(statisticsDevice, password,
          [&](const auto& ip, bool secure, const auto& target, const auto& body) {
        {
          std::lock_guard lock(mutex_);
          if (stopping_.load() || statisticsRevision != selectionRevision_)
            throw std::runtime_error("Statistics request cancelled");
        }
        return exchange_(ip, secure, target, body);
      }, true);
      std::lock_guard lock(mutex_);
      if (statisticsRevision == selectionRevision_) {
        if (!readout.mac.empty() && selected_.device.mac.empty())
          selected_.device.mac = readout.mac;
        if (readout.session) {
          selected_.device.firmware = readout.session->firmware;
          physicalSession_ = std::make_shared<const PhysicalSession>(std::move(*readout.session));
        }
        report_ = std::move(readout.report);
        readingStatistics_ = false;
      }
    }
    if (scanPending) {
      std::vector<Device> found = mockDevices;
      Discovery discovery;
      try {
        auto devices = scanAdar(stopping_);
        discovery.count = devices.size();
        found.insert(found.end(), devices.begin(), devices.end());
      } catch (const std::exception&) {
        discovery.unavailable = true;
      }
      std::lock_guard lock(mutex_);
      devices_ = std::move(found);
      scanning_ = false;
      discoveryStatus_ = discovery;
    }
    std::this_thread::sleep_for(milliseconds(5));
  }
}

}
