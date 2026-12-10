#pragma once
#include <cstdint>

// Desktop-only window preferences (kept apart from the pet save so the save
// format stays identical on every platform). Stored as key=value lines in
// SDL's pref path, next to save.txt.
struct DesktopSettings {
  int scale = 10;            // pixels per sprite pixel
  int opacity = 100;         // percent, 30..100
  bool alwaysOnTop = true;
  bool showHud = true;
  bool showMenuButton = true;  // the small button at the pet's bottom-right
  bool lockPosition = false;   // ignore drags
  bool inputReactions = true;  // react to global keyboard / mouse
  bool hidden = false;         // pet window hidden, tray only
  // Interaction & personality (v0.4)
  bool gazeFollow = true;    // eyes follow the cursor
  bool fling = true;         // throw the pet: it slides and bounces off screen edges
  bool followCursor = false; // 小跟班: walks towards a far-away cursor
  bool bubbles = true;       // thought bubbles next to the head
  bool reminders = true;     // take-a-break / bedtime nudges
  bool doNotDisturb = false; // no lines, no attention seeking
  int weatherMode = 0;       // weather::Mode
  int weatherCity = 0;       // index into weather::kCities
  bool hasPosition = false;
  int x = 0, y = 0;
};

bool loadDesktopSettings(DesktopSettings& out);
bool saveDesktopSettings(const DesktopSettings& s);
