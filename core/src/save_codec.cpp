#include "pixelpetie/save_codec.h"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace pixelpetie {

namespace {

// One table drives both encode and decode so fields can't drift apart.
enum class FieldType : uint8_t { U8, U16, U32 };
struct Field {
  const char* key;
  FieldType type;
  size_t offset;
};

#define PP_FIELD(name, type) {#name, FieldType::type, offsetof(PetState, name)}
const Field kFields[] = {
    PP_FIELD(saveVersion, U16),     PP_FIELD(level, U16),
    PP_FIELD(xp, U32),              PP_FIELD(totalXp, U32),
    PP_FIELD(bornAt, U32),          PP_FIELD(weightGrams, U32),
    PP_FIELD(satiety, U8),          PP_FIELD(mood, U8),
    PP_FIELD(lastUpdateUnix, U32),  PP_FIELD(lastFedUnix, U32),
    PP_FIELD(lastInteractionUnix, U32),
    PP_FIELD(inputXpDay, U32),      PP_FIELD(inputXpToday, U32),
    PP_FIELD(inputRemainder, U32),  PP_FIELD(totalInputs, U32),
    PP_FIELD(totalFeeds, U32),      PP_FIELD(focusSessions, U32),
    PP_FIELD(focusMinutes, U32),    PP_FIELD(skin, U8),
    PP_FIELD(accessory, U8),        PP_FIELD(unlockedSkins, U32),
    PP_FIELD(unlockedAccessories, U32), PP_FIELD(achievements, U32),
    PP_FIELD(homeScene, U8),
};
#undef PP_FIELD

uint32_t readField(const PetState& s, const Field& f) {
  const auto* base = reinterpret_cast<const uint8_t*>(&s) + f.offset;
  switch (f.type) {
    case FieldType::U8: return *base;
    case FieldType::U16: { uint16_t v; std::memcpy(&v, base, 2); return v; }
    default: { uint32_t v; std::memcpy(&v, base, 4); return v; }
  }
}

void writeField(PetState& s, const Field& f, uint32_t v) {
  auto* base = reinterpret_cast<uint8_t*>(&s) + f.offset;
  switch (f.type) {
    case FieldType::U8: *base = static_cast<uint8_t>(v); break;
    case FieldType::U16: { uint16_t x = static_cast<uint16_t>(v); std::memcpy(base, &x, 2); break; }
    default: std::memcpy(base, &v, 4); break;
  }
}

}  // namespace

size_t encodeSave(const PetState& s, char* buf, size_t size) {
  size_t used = 0;
  auto put = [&](const char* key, const char* fmt, auto value) -> bool {
    const int n = std::snprintf(buf + used, size - used, fmt, key, value);
    if (n < 0 || static_cast<size_t>(n) >= size - used) return false;
    used += static_cast<size_t>(n);
    return true;
  };
  if (!buf || size == 0) return 0;
  buf[0] = '\0';
  if (!put("name", "%s=%s\n", s.name)) return 0;
  for (const Field& f : kFields)
    if (!put(f.key, "%s=%lu\n", static_cast<unsigned long>(readField(s, f)))) return 0;
  return used;
}

bool decodeSave(const char* text, PetState& out) {
  if (!text) return false;
  PetState s{};
  bool any = false;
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
          if (std::strlen(f.key) == klen && std::strncmp(line, f.key, klen) == 0) {
            writeField(s, f, static_cast<uint32_t>(std::strtoul(val, nullptr, 10)));
            any = true;
            break;
          }
        }
      }
    }
    if (!end) break;
    line = end + 1;
  }
  if (!any) return false;
  if (s.skin >= sprites::SkinId::Count) s.skin = sprites::SkinId::Mochi;
  if (s.accessory >= sprites::OverlayId::Count) s.accessory = sprites::OverlayId::None;
  if (s.level < 1) s.level = 1;
  if (s.level > kMaxLevel) s.level = kMaxLevel;
  if (s.satiety > 100) s.satiety = 100;
  if (s.mood > 100) s.mood = 100;
  out = s;
  return true;
}

}  // namespace pixelpetie
