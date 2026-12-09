#pragma once
#include <cstdint>

namespace pixelpetie {

// Platform-neutral input. Desktop maps global keyboard/mouse hooks to these,
// the CoreS3 maps touch / USB-serial bridge messages to these.
// Deliberately no key codes: we never need to know *what* the user typed.
enum class InputKind : uint8_t {
  KeyDown,     // any key press
  MouseClick,  // any mouse button press
  Touch,       // tap on the pet (touch screen or clicking the pet itself)
};

enum class InputSide : uint8_t { Auto, Left, Right };

struct InputEvent {
  InputKind kind;
  InputSide side = InputSide::Auto;  // which paw should react; Auto alternates
};

}  // namespace pixelpetie
