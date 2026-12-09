#pragma once
#include <cstddef>

#include "pixelpetie/pet_state.h"

namespace pixelpetie {

// Human-readable "key=value\n" format. Unknown keys are ignored and missing
// keys keep their defaults, so saves stay forward/backward compatible.
// Returns bytes written (excluding NUL), or 0 if the buffer is too small.
size_t encodeSave(const PetState& s, char* buf, size_t bufSize);
bool decodeSave(const char* text, PetState& out);

constexpr size_t kSaveBufferSize = 2048;

}  // namespace pixelpetie
