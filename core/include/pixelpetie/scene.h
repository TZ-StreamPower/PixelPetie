#pragma once
#include <cstdint>

#include "pixelpetie/canvas.h"
#include "pixelpetie/scene_data.h"

namespace pixelpetie {

enum class Weather : uint8_t { Clear, Rain, Snow, Count };

// What the pet's home looks like right now.
struct SceneView {
  scenes::SceneId scene = scenes::SceneId::Indoor;
  scenes::LightingId lighting = scenes::LightingId::Day;
  Weather weather = Weather::Clear;
  // Player's decor choice per scenes::SlotId (DecorId or kNoDecor).
  // nullptr = each slot's default. Usually PetState::decor.
  const uint8_t* decor = nullptr;
};

// Multiply blend, used for time-of-day lighting.
constexpr Rgb multiply(Rgb c, Rgb t) {
  return Rgb{static_cast<uint8_t>(c.r * t.r / 255), static_cast<uint8_t>(c.g * t.g / 255),
             static_cast<uint8_t>(c.b * t.b / 255)};
}

// Tint applied to every non-emissive pixel of the scene, and to the pet,
// so Petie looks like it belongs in the same light.
Rgb sceneTint(const SceneView& v);

// Static layers. Back includes the sky gradient (and stars) when the scene has
// a sky. These do not change frame to frame, so platforms can cache them.
void drawSceneLayer(Canvas& c, const SceneView& v, scenes::Layer layer, int x, int y, int scale);

// Animated effects drawn between back layer and pet: rain / snow (outdoors, or
// seen through the window indoors) and fireflies on outdoor nights.
void drawSceneEffects(Canvas& c, const SceneView& v, uint32_t ms, int x, int y, int scale);

// Draw the pet where the scene wants it, lit by the scene.
void drawPetInScene(Canvas& c, const SceneView& v, sprites::FrameId frame, const Outfit& outfit, int x, int y,
                    int scale);

// Decor library thumbnails (daylight colours). `grey` = locked.
void decorSize(scenes::DecorId d, int& w, int& h);
void drawDecorIcon(Canvas& c, scenes::DecorId d, int x, int y, int scale, bool grey = false);

// Pet bounding box in screen pixels (for touch hit-testing).
struct Rect {
  int x, y, w, h;
};
Rect petRectInScene(const SceneView& v, int x, int y, int scale);

// Local hour (0-23) -> lighting: dawn 5-7, day 7-17, dusk 17-19, night otherwise.
scenes::LightingId lightingForHour(int hour);
// Deterministic "weather of the day" so every device agrees without a network.
Weather weatherForDay(uint32_t dayIndex);

}  // namespace pixelpetie
