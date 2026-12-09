#pragma once
#include <cstdint>

namespace pixelpetie {

// Pomodoro-style focus timer. Wall-clock based so it survives sleep/suspend.
class FocusTimer {
 public:
  void start(uint32_t nowUnix, uint32_t durationSeconds);
  void cancel();
  bool running() const { return running_; }
  uint32_t durationSeconds() const { return duration_; }
  uint32_t remainingSeconds(uint32_t nowUnix) const;
  // Returns true exactly once when the session completes.
  bool pollCompleted(uint32_t nowUnix);

 private:
  bool running_ = false;
  uint32_t startedAt_ = 0;
  uint32_t duration_ = 0;
};

}  // namespace pixelpetie
