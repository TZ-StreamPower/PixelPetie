#include "save_file.h"

#include <SDL3/SDL.h>

#include <string>

#include "pixelpetie/save_codec.h"

namespace {
std::string savePath() {
  char* pref = SDL_GetPrefPath("StreamPower", "PixelPetie");
  if (!pref) return "pixelpetie_save.txt";
  std::string p = std::string(pref) + "save.txt";
  SDL_free(pref);
  return p;
}
}  // namespace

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
  // Write to a temp file first so a crash mid-write never corrupts the save.
  const std::string path = savePath();
  const std::string tmp = path + ".tmp";
  if (!SDL_SaveFile(tmp.c_str(), buf, n)) return false;
  SDL_RemovePath(path.c_str());
  return SDL_RenamePath(tmp.c_str(), path.c_str());
}
