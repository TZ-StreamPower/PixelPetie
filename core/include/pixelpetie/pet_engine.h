#pragma once
#include <cstdint>

#include "pixelpetie/achievements.h"
#include "pixelpetie/clock.h"
#include "pixelpetie/focus_timer.h"
#include "pixelpetie/input.h"
#include "pixelpetie/pet_state.h"
#include "pixelpetie/rules.h"

namespace pixelpetie {

enum class GameEventKind : uint8_t { LevelUp, AchievementUnlocked, FocusCompleted, Fed };

struct GameEvent {
  GameEventKind kind;
  uint32_t value;  // new level / AchievementId / focus minutes / 0
};

enum class FeedResult : uint8_t { Ok, Full, Cooldown };

// The whole pet simulation. No I/O, no allocation, no platform headers:
// identical behaviour on desktop, ESP32 and (later) iOS.
class PetEngine {
 public:
  explicit PetEngine(const Rules& rules = Rules{}) : rules_(rules) {}

  // Start a brand new pet.
  void hatch(const Now& now, const char* name = "Petie");
  // Continue from a saved state; applies offline time (hunger decay etc.).
  void load(const PetState& state, const Now& now);

  void update(const Now& now);
  void onInput(const InputEvent& ev, const Now& now);
  FeedResult feed(const Now& now);
  void startFocus(const Now& now, uint32_t minutes);
  void cancelFocus() { focus_.cancel(); }

  bool equipSkin(sprites::SkinId skin);
  bool equipAccessory(sprites::OverlayId acc);
  void setHomeScene(uint8_t scene) { s_.homeScene = scene; dirty_ = true; }

  const PetState& state() const { return s_; }
  const Rules& rules() const { return rules_; }
  const FocusTimer& focus() const { return focus_; }
  sprites::FrameId frame(const Now& now) const;
  bool dirty() const { return dirty_; }   // state changed since last save
  void markSaved() { dirty_ = false; }

  // Drain UI / platform notifications (level up toast, Steam achievement...).
  bool pollEvent(GameEvent& out);

 private:
  void addXp(uint32_t amount);
  void unlock(AchievementId id);
  void checkAchievements(const Now& now);
  void applyElapsed(uint32_t nowUnix);
  void push(GameEventKind kind, uint32_t value);

  Rules rules_;
  PetState s_{};
  FocusTimer focus_{};
  bool dirty_ = false;

  // Animation (not persisted)
  bool nextPawLeft_ = true;
  bool lastPawLeft_ = true;
  uint32_t pawDownUntilMs_ = 0;
  uint32_t eatUntilMs_ = 0;

  static constexpr int kQueueSize = 8;
  GameEvent queue_[kQueueSize]{};
  int qHead_ = 0, qLen_ = 0;
};

}  // namespace pixelpetie
