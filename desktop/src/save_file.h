#pragma once
#include "pixelpetie/pet_state.h"

// Persists the pet in the per-user app data folder
// (e.g. %APPDATA%/StreamPower/PixelPetie/save.txt). Steam Cloud can sync this file later.
bool loadPet(pixelpetie::PetState& out);
bool savePet(const pixelpetie::PetState& state);
