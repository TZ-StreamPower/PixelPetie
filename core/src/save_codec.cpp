#include "pixelpetie/save_codec.h"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "pixelpetie/pet_engine.h"

namespace pixelpetie {

namespace {

// One table drives both encode and decode so fields can't drift apart.
enum class FieldType : uint8_t { U8, U16, U32, U8Array };
struct Field {
  const char* key;
  FieldType type;
  size_t offset;
  uint8_t count;  // for arrays
};

#define PP_FIELD(key, member, type) {key, FieldType::type, offsetof(PetState, member), 1}
#define PP_ARRAY(key, member, n) {key, FieldType::U8Array, offsetof(PetState, member), static_cast<uint8_t>(n)}
const Field kFields[] = {
    PP_FIELD("saveVersion", saveVersion, U16),
    PP_FIELD("level", level, U16),
    PP_FIELD("xp", xp, U32),
    PP_FIELD("totalXp", totalXp, U32),
    PP_FIELD("coins", coins, U32),
    PP_FIELD("coinsEarned", coinsEarned, U32),
    PP_FIELD("bornAt", bornAt, U32),
    PP_FIELD("weightGrams", weightGrams, U32),
    PP_FIELD("satiety", satiety, U8),
    PP_FIELD("mood", mood, U8),
    PP_FIELD("lastUpdateUnix", lastUpdateUnix, U32),
    PP_FIELD("lastFedUnix", lastFedUnix, U32),
    PP_FIELD("lastInteractionUnix", lastInteractionUnix, U32),
    PP_FIELD("inputXpDay", inputXpDay, U32),
    PP_FIELD("inputXpToday", inputXpToday, U32),
    PP_FIELD("inputRemainder", inputRemainder, U32),
    PP_FIELD("totalInputs", totalInputs, U32),
    PP_FIELD("totalFeeds", totalFeeds, U32),
    PP_FIELD("totalPets", totalPets, U32),
    PP_FIELD("focusSessions", focusSessions, U32),
    PP_FIELD("focusMinutes", focusMinutes, U32),
    PP_FIELD("decorChanges", decorChanges, U32),
    PP_ARRAY("food", food, kFoodCount),
    PP_FIELD("foodsTasted", foodsTasted, U32),
    PP_FIELD("skin", outfit.skin, U8),
    PP_ARRAY("outfit", outfit.slots, kOutfitSlots),
    PP_FIELD("ownedSkins", ownedSkins, U32),
    PP_FIELD("ownedSkinsHi", ownedSkinsHi, U32),
    PP_FIELD("ownedAccessories", ownedAccessories, U32),
    PP_FIELD("homeScene", homeScene, U8),
    PP_ARRAY("decor", decor, kDecorSlots),
    PP_FIELD("ownedDecorLo", ownedDecorLo, U32),
    PP_FIELD("ownedDecorHi", ownedDecorHi, U32),
    PP_FIELD("ownedDecor2", ownedDecor2, U32),
    PP_FIELD("ownedDecor3", ownedDecor3, U32),
    PP_FIELD("achievements", achievements, U32),
    PP_FIELD("focusLengthMin", focusLengthMin, U8),
    PP_FIELD("shortBreakMin", shortBreakMin, U8),
    PP_FIELD("longBreakMin", longBreakMin, U8),
    PP_FIELD("cycleLength", cycleLength, U8),
    PP_FIELD("dailyGoalMin", dailyGoalMin, U16),
    PP_FIELD("cycleProgress", cycleProgress, U8),
    PP_FIELD("focusPhase", focusPhase, U8),
    PP_FIELD("focusPaused", focusPaused, U8),
    PP_FIELD("phaseStartUnix", phaseStartUnix, U32),
    PP_FIELD("phaseDurationSec", phaseDurationSec, U32),
    PP_FIELD("pausedRemainingSec", pausedRemainingSec, U32),
    PP_FIELD("focusDay", focusDay, U32),
    PP_FIELD("focusMinutesToday", focusMinutesToday, U16),
    PP_FIELD("lastSessionDay", lastSessionDay, U32),
    PP_FIELD("streakDays", streakDays, U16),
    PP_FIELD("bestStreak", bestStreak, U16),
};
#undef PP_FIELD
#undef PP_ARRAY

uint32_t readScalar(const PetState& s, const Field& f) {
  const auto* base = reinterpret_cast<const uint8_t*>(&s) + f.offset;
  switch (f.type) {
    case FieldType::U8: return *base;
    case FieldType::U16: { uint16_t v; std::memcpy(&v, base, 2); return v; }
    default: { uint32_t v; std::memcpy(&v, base, 4); return v; }
  }
}

void writeScalar(PetState& s, const Field& f, uint32_t v) {
  auto* base = reinterpret_cast<uint8_t*>(&s) + f.offset;
  switch (f.type) {
    case FieldType::U8: *base = static_cast<uint8_t>(v); break;
    case FieldType::U16: { uint16_t x = static_cast<uint16_t>(v); std::memcpy(base, &x, 2); break; }
    default: std::memcpy(base, &v, 4); break;
  }
}

}  // namespace

size_t encodeSave(const PetState& s, char* buf, size_t size) {
  if (!buf || size == 0) return 0;
  size_t used = 0;
  auto append = [&](const char* text) -> bool {
    const size_t n = std::strlen(text);
    if (used + n >= size) return false;
    std::memcpy(buf + used, text, n + 1);
    used += n;
    return true;
  };
  char tmp[96];
  buf[0] = '\0';
  std::snprintf(tmp, sizeof(tmp), "name=%s\n", s.name);
  if (!append(tmp)) return 0;
  for (const Field& f : kFields) {
    if (f.type == FieldType::U8Array) {
      std::snprintf(tmp, sizeof(tmp), "%s=", f.key);
      if (!append(tmp)) return 0;
      const auto* arr = reinterpret_cast<const uint8_t*>(&s) + f.offset;
      for (int i = 0; i < f.count; ++i) {
        std::snprintf(tmp, sizeof(tmp), i ? ",%u" : "%u", static_cast<unsigned>(arr[i]));
        if (!append(tmp)) return 0;
      }
      if (!append("\n")) return 0;
    } else {
      std::snprintf(tmp, sizeof(tmp), "%s=%lu\n", f.key, static_cast<unsigned long>(readScalar(s, f)));
      if (!append(tmp)) return 0;
    }
  }
  return used;
}

bool decodeSave(const char* text, PetState& out) {
  if (!text) return false;
  PetState s{};
  // Slots added by newer scenes keep their defaults when an older save is read.
  applyStarterDefaults(s);
  bool any = false, hasDecor = false;
  const char* line = text;
  while (*line) {
    const char* end = std::strchr(line, '\n');
    const size_t len = end ? static_cast<size_t>(end - line) : std::strlen(line);
    const char* eq = static_cast<const char*>(std::memchr(line, '=', len));
    if (eq) {
      const size_t klen = static_cast<size_t>(eq - line);
      const char* val = eq + 1;
      const size_t vlen = len - klen - 1;
      if (klen == 4 && std::strncmp(line, "name", 4) == 0) {
        const size_t n = vlen < sizeof(s.name) - 1 ? vlen : sizeof(s.name) - 1;
        std::memcpy(s.name, val, n);
        s.name[n] = '\0';
        any = true;
      } else {
        for (const Field& f : kFields) {
          if (std::strlen(f.key) != klen || std::strncmp(line, f.key, klen) != 0) continue;
          any = true;
          if (f.type == FieldType::U8Array) {
            auto* arr = reinterpret_cast<uint8_t*>(&s) + f.offset;
            const char* p = val;
            const char* stop = val + vlen;
            for (int i = 0; i < f.count && p < stop; ++i) {
              char* next = nullptr;
              arr[i] = static_cast<uint8_t>(std::strtoul(p, &next, 10));
              if (!next || next == p) break;
              p = (*next == ',') ? next + 1 : stop;
            }
            if (std::strcmp(f.key, "decor") == 0) hasDecor = true;
          } else {
            writeScalar(s, f, static_cast<uint32_t>(std::strtoul(val, nullptr, 10)));
          }
          break;
        }
      }
    }
    if (!end) break;
    line = end + 1;
  }
  if (!any) return false;

  // Sanitise / migrate.
  (void)hasDecor;
  s.ownedSkins |= 1u;
  s.ownedAccessories |= 1u;
  if (s.outfit.skin >= sprites::SkinId::Count) s.outfit.skin = sprites::SkinId::Mochi;
  for (auto& o : s.outfit.slots)
    if (o >= sprites::OverlayId::Count) o = sprites::OverlayId::None;
  for (int i = 0; i < kDecorSlots; ++i)
    if (s.decor[i] != scenes::kNoDecor &&
        (s.decor[i] >= static_cast<uint8_t>(scenes::DecorId::Count) ||
         scenes::kDecor[s.decor[i]].kind != scenes::kSlots[i].kind))
      s.decor[i] = scenes::kSlots[i].defaultDecor;
  if (s.homeScene >= static_cast<uint8_t>(scenes::SceneId::Count)) s.homeScene = 0;
  if (s.level < 1) s.level = 1;
  if (s.level > kMaxLevel) s.level = kMaxLevel;
  if (s.satiety > 100) s.satiety = 100;
  if (s.mood > 100) s.mood = 100;
  if (s.focusPhase > static_cast<uint8_t>(FocusPhase::LongBreak)) s.focusPhase = 0;
  if (s.cycleLength == 0) s.cycleLength = 4;
  if (s.focusLengthMin == 0) s.focusLengthMin = 25;
  s.saveVersion = 2;
  out = s;
  return true;
}

}  // namespace pixelpetie
