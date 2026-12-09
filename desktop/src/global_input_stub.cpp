// Linux / other: no global hook yet. Ideas: XInput2 raw events on X11,
// libinput/evdev (needs the `input` group) on Wayland. See docs/ROADMAP.md.
#include "global_input.h"

namespace global_input {
bool start() { return false; }
void stop() {}
uint32_t takeKeyPresses() { return 0; }
uint32_t takeMouseClicks() { return 0; }
const char* status() { return "global input: not supported here (window-focus only)"; }
}  // namespace global_input
