#include "desktop_settings.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {
std::string settingsPath() {
  char* pref = SDL_GetPrefPath("StreamPower", "PixelPetie");
  if (!pref) return "pixelpetie_settings.txt";
  std::string p = std::string(pref) + "settings.txt";
  SDL_free(pref);
  return p;
}

int clampInt(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
}  // namespace

bool loadDesktopSettings(DesktopSettings& s) {
  size_t size = 0;
  char* data = static_cast<char*>(SDL_LoadFile(settingsPath().c_str(), &size));
  if (!data) return false;
  char* save = nullptr;
  for (char* line = SDL_strtok_r(data, "\r\n", &save); line; line = SDL_strtok_r(nullptr, "\r\n", &save)) {
    char* eq = std::strchr(line, '=');
    if (!eq) continue;
    *eq = 0;
    const char* k = line;
    const int v = std::atoi(eq + 1);
    if (!std::strcmp(k, "scale")) s.scale = clampInt(v, 2, 20);
    else if (!std::strcmp(k, "opacity")) s.opacity = clampInt(v, 30, 100);
    else if (!std::strcmp(k, "alwaysOnTop")) s.alwaysOnTop = v != 0;
    else if (!std::strcmp(k, "showHud")) s.showHud = v != 0;
    else if (!std::strcmp(k, "showMenuButton")) s.showMenuButton = v != 0;
    else if (!std::strcmp(k, "lockPosition")) s.lockPosition = v != 0;
    else if (!std::strcmp(k, "inputReactions")) s.inputReactions = v != 0;
    else if (!std::strcmp(k, "hidden")) s.hidden = v != 0;
    else if (!std::strcmp(k, "gazeFollow")) s.gazeFollow = v != 0;
    else if (!std::strcmp(k, "fling")) s.fling = v != 0;
    else if (!std::strcmp(k, "followCursor")) s.followCursor = v != 0;
    else if (!std::strcmp(k, "bubbles")) s.bubbles = v != 0;
    else if (!std::strcmp(k, "reminders")) s.reminders = v != 0;
    else if (!std::strcmp(k, "doNotDisturb")) s.doNotDisturb = v != 0;
    else if (!std::strcmp(k, "weatherMode")) s.weatherMode = clampInt(v, 0, 63);
    else if (!std::strcmp(k, "weatherCity")) s.weatherCity = clampInt(v, 0, 255);
    else if (!std::strcmp(k, "x")) { s.x = v; s.hasPosition = true; }
    else if (!std::strcmp(k, "y")) s.y = v;
  }
  SDL_free(data);
  return true;
}

bool saveDesktopSettings(const DesktopSettings& s) {
  char buf[768];
  const int n = std::snprintf(buf, sizeof(buf),
                              "scale=%d\nopacity=%d\nalwaysOnTop=%d\nshowHud=%d\nshowMenuButton=%d\n"
                              "lockPosition=%d\ninputReactions=%d\nhidden=%d\n"
                              "gazeFollow=%d\nfling=%d\nfollowCursor=%d\nbubbles=%d\nreminders=%d\n"
                              "doNotDisturb=%d\nweatherMode=%d\nweatherCity=%d\nx=%d\ny=%d\n",
                              s.scale, s.opacity, s.alwaysOnTop, s.showHud, s.showMenuButton, s.lockPosition,
                              s.inputReactions, s.hidden, s.gazeFollow, s.fling, s.followCursor, s.bubbles,
                              s.reminders, s.doNotDisturb, s.weatherMode, s.weatherCity, s.x, s.y);
  if (n <= 0 || n >= int(sizeof(buf))) return false;
  return SDL_SaveFile(settingsPath().c_str(), buf, size_t(n));
}
