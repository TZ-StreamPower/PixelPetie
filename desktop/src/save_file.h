#pragma once
#include "pixelpetie/pet_state.h"

// Persists the pet in the per-user app data folder
// (e.g. %APPDATA%/StreamPower/PixelPetie/save.txt). Steam Cloud can sync this file later.
bool loadPet(pixelpetie::PetState& out);
bool savePet(const pixelpetie::PetState& state);

// Desktop-only window preferences (size, opacity, ...), kept apart from the pet save
// so the save format stays shared with the CoreS3. Stored as desktop.txt next to save.txt.
struct DesktopSettings {
  int scale = 10;          // screen pixels per sprite pixel
  int opacityPct = 100;    // window opacity
  bool alwaysOnTop = true;
  bool showHud = true;
  bool hasPosition = false;
  int x = 0, y = 0;        // last window position
};
bool loadDesktopSettings(DesktopSettings& out);
bool saveDesktopSettings(const DesktopSettings& s);
