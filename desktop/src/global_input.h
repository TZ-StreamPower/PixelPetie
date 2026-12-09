#pragma once
#include <cstdint>

// System-wide keyboard / mouse activity, BongoCat style: the pet reacts even
// when its window is not focused.
//
// Privacy rule (also important for Steam review): implementations only COUNT
// presses. Key codes / text are never stored, logged or sent anywhere.
namespace global_input {

// Returns false if the platform has no hook or permission was denied
// (the app then falls back to events delivered to its own window).
bool start();
void stop();

// Presses since the last call. Call once per frame from the main thread.
uint32_t takeKeyPresses();
uint32_t takeMouseClicks();

// Human readable status for the HUD / logs.
const char* status();

}  // namespace global_input
