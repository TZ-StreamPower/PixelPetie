#include "save_file.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstring>
#include <string>

#include "pixelpetie/save_codec.h"

namespace {
std::string prefFile(const char* name) {
  char* pref = SDL_GetPrefPath("StreamPower", "PixelPetie");
  if (!pref) return std::string("pixelpetie_") + name;
  std::string p = std::string(pref) + name;
  SDL_free(pref);
  return p;
}
std::string savePath() { return prefFile("save.txt"); }

bool writeAtomically(const std::string& path, const void* data, size_t n) {
  // Write to a temp file first so a crash mid-write never corrupts the file.
  const std::string tmp = path + ".tmp";
  if (!SDL_SaveFile(tmp.c_str(), data, n)) return false;
  SDL_RemovePath(path.c_str());
  return SDL_RenamePath(tmp.c_str(), path.c_str());
}
}  // namespace

bool loadDesktopSettings(DesktopSettings& out) {
  size_t size = 0;
  void* data = SDL_LoadFile(prefFile("desktop.txt").c_str(), &size);
  if (!data) return false;
  std::string text(static_cast<const char*>(data), size);
  SDL_free(data);
  size_t pos = 0;
  while (pos < text.size()) {
    size_t end = text.find('\n', pos);
    if (end == std::string::npos) end = text.size();
    const std::string line = text.substr(pos, end - pos);
    pos = end + 1;
    char key[32];
    int a = 0, b = 0;
    const int got = std::sscanf(line.c_str(), "%31[^=]=%d,%d", key, &a, &b);
    if (got < 2) continue;
    if (!std::strcmp(key, "scale")) out.scale = a;
    else if (!std::strcmp(key, "opacity")) out.opacityPct = a;
    else if (!std::strcmp(key, "on_top")) out.alwaysOnTop = a != 0;
    else if (!std::strcmp(key, "hud")) out.showHud = a != 0;
    else if (!std::strcmp(key, "pos") && got == 3) {
      out.hasPosition = true;
      out.x = a;
      out.y = b;
    }
  }
  return true;
}

bool saveDesktopSettings(const DesktopSettings& s) {
  char buf[256];
  int n = std::snprintf(buf, sizeof(buf), "scale=%d\nopacity=%d\non_top=%d\nhud=%d\n", s.scale, s.opacityPct,
                        s.alwaysOnTop ? 1 : 0, s.showHud ? 1 : 0);
  if (s.hasPosition && n > 0 && n < int(sizeof(buf)))
    n += std::snprintf(buf + n, sizeof(buf) - size_t(n), "pos=%d,%d\n", s.x, s.y);
  if (n <= 0 || n >= int(sizeof(buf))) return false;
  return writeAtomically(prefFile("desktop.txt"), buf, size_t(n));
}

bool loadPet(pixelpetie::PetState& out) {
  size_t size = 0;
  void* data = SDL_LoadFile(savePath().c_str(), &size);
  if (!data) return false;
  const bool ok = pixelpetie::decodeSave(static_cast<const char*>(data), out);
  SDL_free(data);
  return ok;
}

bool savePet(const pixelpetie::PetState& state) {
  char buf[pixelpetie::kSaveBufferSize];
  const size_t n = pixelpetie::encodeSave(state, buf, sizeof(buf));
  if (n == 0) return false;
  return writeAtomically(savePath(), buf, n);
}
