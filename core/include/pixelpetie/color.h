#pragma once
#include <cstdint>

namespace pixelpetie {

struct Rgb {
  uint8_t r, g, b;
};

// RGB565 for ESP32 / M5GFX style displays.
constexpr uint16_t toRgb565(Rgb c) {
  return static_cast<uint16_t>(((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3));
}

}  // namespace pixelpetie
