#pragma once
#include <cstdint>

namespace pixelpetie {

// Every platform passes "now" into the core; the core never reads a clock itself.
// This keeps logic deterministic and unit-testable.
struct Now {
  uint32_t sec;   // wall clock unix seconds (age, hunger decay, achievements by date)
  uint32_t ms;    // monotonic milliseconds (animation timing)
};

}  // namespace pixelpetie
