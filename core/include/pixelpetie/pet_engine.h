#pragma once
#include <cstdint>

#include "pixelpetie/achievements.h"
#include "pixelpetie/clock.h"
#include "pixelpetie/input.h"
#include "pixelpetie/pet_state.h"
#include "pixelpetie/rules.h"

namespace pixelpetie {

enum class GameEventKind : uint8_t {
  LevelUp,              // value = new level
  AchievementUnlocked,  // value = AchievementId
  FocusCompleted,       // value = minutes
  BreakCompleted,       // value = 0
  Fed,                  // value = FoodId
  CoinsEarned,          // value = amount
};

struct GameEvent {
  GameEventKind kind;
  uint32_t value;
};

enum class FeedResult : uint8_t { Ok, Full, Cooldown, NoFood };
enum class ShopResult : uint8_t { Ok, NotEnoughCoins, Locked, AlreadyOwned };

// The whole pet simulation. No I/O, no allocation, no platform headers:
// identical behaviour on desktop, ESP32 and (later) iOS.
class PetEngine {
 public:
  explicit PetEngine(const Rules& rules = Rules{}) : rules_(rules) {}

  // ---- lifecycle
  void hatch(const Now& now, const char* name = "Petie");
  void load(const PetState& state, const Now& now);  // applies offline time
  void update(const Now& now);                        // call every frame

  // ---- interaction
  void onInput(const InputEvent& ev, const Now& now);  // key / click / tap
  void onPat(const Now& now);                          // finger held on the pet

  // ---- food & shop
  FeedResult feed(const Now& now, items::FoodId food);
  ShopResult buyFood(items::FoodId food, uint8_t count = 1);
  bool foodUnlocked(items::FoodId food) const;
  // First food in inventory (for one-button feeding on desktop), or Count if none.
  items::FoodId firstOwnedFood() const;

  // Favourite food of the current species (eating it gives extra mood and a Love reaction).
  items::FoodId favoriteFood() const;

  // ---- wardrobe
  ShopResult buySkin(sprites::SkinId skin);
  ShopResult buyAccessory(sprites::OverlayId acc);
  bool equipSkin(sprites::SkinId skin);
  // Equips into the accessory's slot; equipping the worn item takes it off.
  bool toggleAccessory(sprites::OverlayId acc);
  // Switch to another species: wears its first owned skin. False if none is owned.
  bool equipSpecies(sprites::SpeciesId species);
  sprites::SpeciesId species() const { return speciesOf(s_.outfit.skin); }
  bool skinUnlocked(sprites::SkinId skin) const;
  bool accessoryUnlocked(sprites::OverlayId acc) const;

  // ---- home
  void setHomeScene(uint8_t scene);
  ShopResult buyDecor(scenes::DecorId decor);
  bool decorUnlocked(scenes::DecorId decor) const;
  // Put an owned decor item (or kNoDecor) into a slot of matching kind.
  bool placeDecor(scenes::SlotId slot, uint8_t decor);

  // ---- focus (pomodoro)
  void focusStart(const Now& now);  // Idle -> Focus, or start the next focus after a break
  void focusPause(const Now& now);
  void focusResume(const Now& now);
  void focusSkip(const Now& now);   // end the current phase early (no reward for skipped focus)
  void focusStop(const Now& now);   // back to Idle
  void setFocusLength(uint8_t minutes);
  void setDailyGoal(uint16_t minutes);
  FocusPhase focusPhase() const { return static_cast<FocusPhase>(s_.focusPhase); }
  bool focusPaused() const { return s_.focusPaused != 0; }
  uint32_t focusRemaining(const Now& now) const;
  uint16_t focusMinutesToday(const Now& now) const;

  // ---- expressions & test mode
  // Play an expression now (emote panel). Counts toward the 表情包大师 achievement.
  void playExpression(sprites::FrameId f, const Now& now, uint32_t durationMs = 1800);
  // Sandbox: unlimited coins, everything unlocked/owned, food never runs out.
  void setSandbox(bool on);
  bool sandbox() const { return s_.sandbox != 0; }

  // ---- queries
  const PetState& state() const { return s_; }
  const Rules& rules() const { return rules_; }
  uint32_t dayIndex(uint32_t unixSec) const;  // local day
  sprites::FrameId frame(const Now& now) const;
  int eatingFood(const Now& now) const;  // FoodId being eaten, or -1
  bool dirty() const { return dirty_; }
  void markSaved() { dirty_ = false; }
  bool pollEvent(GameEvent& out);  // UI toasts, Steam achievements, sounds

 private:
  void addXp(uint32_t amount);
  void addCoins(uint32_t amount);
  void unlock(AchievementId id);
  void checkAchievements(const Now& now);
  void applyElapsed(uint32_t nowUnix);
  void grantFreeItems();
  void startPhase(FocusPhase phase, uint32_t minutes, const Now& now);
  void completePhase(const Now& now);
  void react(sprites::FrameId f, uint32_t durationMs, const Now& now);
  void react(sprites::FrameId f, uint32_t durationMs);  // at the last known time
  void reactShop(ShopResult r);
  void push(GameEventKind kind, uint32_t value);

  Rules rules_;
  PetState s_{};
  bool dirty_ = false;

  // Animation (not persisted)
  bool nextPawLeft_ = true;
  bool lastPawLeft_ = true;
  uint32_t pawDownUntilMs_ = 0;
  sprites::FrameId reaction_ = sprites::FrameId::IdleOpen;
  uint32_t reactionUntilMs_ = 0;
  int eatingFood_ = -1;
  uint32_t tapWindowStartMs_ = 0;
  uint8_t tapsInWindow_ = 0;
  uint32_t patAccumMs_ = 0;
  uint32_t lastPatMs_ = 0;
  bool celebratePending_ = false;
  uint32_t clockMs_ = 0;  // last ms seen, for reactions from calls without a Now
  uint32_t burstStartMs_ = 0;
  uint16_t burstInputs_ = 0;
  uint32_t burstCooldownUntilMs_ = 0;
  bool greetPending_ = false;
  bool celebrateAfterEat_ = false;  // favourite food: Love once chewing ends

  static constexpr int kQueueSize = 12;
  GameEvent queue_[kQueueSize]{};
  int qHead_ = 0, qLen_ = 0;
};

// Fill decor slots with their defaults and grant the free starter items.
void applyStarterDefaults(PetState& s);

}  // namespace pixelpetie
