#pragma once
#include <atomic>
#include <cstdint>
#include <mutex>
#include <thread>

#include "pixelpetie/personality.h"

// Real-world weather for the personality system.
//
// Fetched from Open-Meteo (no API key) with the system `curl` in a background
// thread every 30 minutes, for a city the player picks from a short preset
// list in the menu — no IP geolocation, nothing about the player is sent.
// NOTE: Open-Meteo's free tier is for non-commercial use; a Steam release
// needs their commercial plan or another provider (see docs/PERSONALITY.md).
namespace weather {

struct City {
  const char* nameZh;
  float lat, lon;
};
extern const City kCities[];
extern const int kCityCount;

// Menu modes: off, live (city), or a fixed weather for testing / preference.
enum Mode : int { kOff = 0, kLive = 1, kManualFirst = 2 };  // kManualFirst + (WeatherKind - 1)
constexpr int kModeCount = kManualFirst + static_cast<int>(pixelpetie::WeatherKind::Count) - 1;
const char* modeNameZh(int mode);

class Service {
 public:
  ~Service();
  void configure(int mode, int city);  // call whenever the settings change
  // Latest known weather (Unknown while fetching / offline / off).
  pixelpetie::WorldInfo current() const;
  const char* statusZh() const;

 private:
  void worker();
  std::thread thread_;
  std::atomic<bool> stop_{false};
  std::atomic<int> mode_{kOff};
  std::atomic<int> city_{0};
  std::atomic<int> generation_{0};
  mutable std::mutex mu_;
  pixelpetie::WeatherKind live_ = pixelpetie::WeatherKind::Unknown;
  int8_t liveTemp_ = pixelpetie::kNoTemperature;
  bool failed_ = false;
};

// Exposed for tests / tools: parse an Open-Meteo "current" response.
bool parseOpenMeteo(const char* json, pixelpetie::WeatherKind& kind, int8_t& tempC);
pixelpetie::WeatherKind fromWmoCode(int code);

}  // namespace weather
