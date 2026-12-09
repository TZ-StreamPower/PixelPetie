#include "pixelpetie/focus_timer.h"

namespace pixelpetie {

void FocusTimer::start(uint32_t nowUnix, uint32_t durationSeconds) {
  running_ = durationSeconds > 0;
  startedAt_ = nowUnix;
  duration_ = durationSeconds;
}

void FocusTimer::cancel() { running_ = false; }

uint32_t FocusTimer::remainingSeconds(uint32_t nowUnix) const {
  if (!running_) return 0;
  const uint32_t end = startedAt_ + duration_;
  return nowUnix >= end ? 0 : end - nowUnix;
}

bool FocusTimer::pollCompleted(uint32_t nowUnix) {
  if (!running_ || nowUnix < startedAt_ + duration_) return false;
  running_ = false;
  return true;
}

}  // namespace pixelpetie
