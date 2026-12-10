#include "weather.h"

#include <SDL3/SDL.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace weather {

using pixelpetie::WeatherKind;

const City kCities[] = {
    {"北京", 39.90f, 116.40f},  {"上海", 31.23f, 121.47f},  {"广州", 23.13f, 113.26f}, {"深圳", 22.54f, 114.06f},
    {"杭州", 30.27f, 120.15f},  {"南京", 32.06f, 118.80f},  {"成都", 30.66f, 104.06f}, {"重庆", 29.56f, 106.55f},
    {"武汉", 30.59f, 114.31f},  {"西安", 34.34f, 108.94f},  {"天津", 39.13f, 117.20f}, {"苏州", 31.30f, 120.58f},
    {"长沙", 28.23f, 112.94f},  {"郑州", 34.75f, 113.63f},  {"青岛", 36.07f, 120.38f}, {"厦门", 24.48f, 118.09f},
    {"昆明", 25.04f, 102.71f},  {"沈阳", 41.80f, 123.43f},  {"哈尔滨", 45.80f, 126.53f}, {"香港", 22.32f, 114.17f},
    {"台北", 25.03f, 121.57f},  {"新加坡", 1.35f, 103.82f}, {"东京", 35.68f, 139.69f}, {"首尔", 37.57f, 126.98f},
    {"伦敦", 51.51f, -0.13f},   {"纽约", 40.71f, -74.01f},  {"洛杉矶", 34.05f, -118.24f}, {"悉尼", -33.87f, 151.21f},
};
const int kCityCount = int(sizeof(kCities) / sizeof(kCities[0]));

const char* modeNameZh(int mode) {
  if (mode == kOff) return "关闭";
  if (mode == kLive) return "联网";
  const int k = mode - kManualFirst + 1;
  if (k > 0 && k < int(WeatherKind::Count)) return pixelpetie::weatherNameZh(static_cast<WeatherKind>(k));
  return "关闭";
}

WeatherKind fromWmoCode(int c) {
  if (c <= 1) return WeatherKind::Clear;
  if (c <= 3) return WeatherKind::Cloudy;
  if (c == 45 || c == 48) return WeatherKind::Fog;
  if ((c >= 51 && c <= 67) || (c >= 80 && c <= 82)) return WeatherKind::Rain;
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return WeatherKind::Snow;
  if (c >= 95) return WeatherKind::Storm;
  return WeatherKind::Cloudy;
}

bool parseOpenMeteo(const char* json, WeatherKind& kind, int8_t& tempC) {
  if (!json) return false;
  const char* cur = std::strstr(json, "\"current\":");
  if (!cur) return false;
  const char* code = std::strstr(cur, "\"weather_code\":");
  const char* temp = std::strstr(cur, "\"temperature_2m\":");
  if (!code || !temp) return false;
  kind = fromWmoCode(std::atoi(code + std::strlen("\"weather_code\":")));
  const double t = std::strtod(temp + std::strlen("\"temperature_2m\":"), nullptr);
  tempC = static_cast<int8_t>(t < -60 ? -60 : (t > 60 ? 60 : std::lround(t)));
  return true;
}

Service::~Service() {
  stop_ = true;
  if (thread_.joinable()) thread_.join();
}

void Service::configure(int mode, int city) {
  const bool changed = mode != mode_.load() || city != city_.load();
  mode_ = mode;
  city_ = city < 0 || city >= kCityCount ? 0 : city;
  if (changed) {
    std::lock_guard<std::mutex> lock(mu_);
    live_ = WeatherKind::Unknown;
    liveTemp_ = pixelpetie::kNoTemperature;
    failed_ = false;
    ++generation_;
  }
  if (mode == kLive && !thread_.joinable()) thread_ = std::thread([this] { worker(); });
}

pixelpetie::WorldInfo Service::current() const {
  pixelpetie::WorldInfo w;
  const int mode = mode_.load();
  if (mode == kLive) {
    std::lock_guard<std::mutex> lock(mu_);
    w.weather = live_;
    w.temperatureC = liveTemp_;
  } else if (mode >= kManualFirst) {
    w.weather = static_cast<WeatherKind>(mode - kManualFirst + 1);
  }
  return w;
}

const char* Service::statusZh() const {
  if (mode_.load() != kLive) return "";
  std::lock_guard<std::mutex> lock(mu_);
  if (live_ != WeatherKind::Unknown) return "已更新";
  return failed_ ? "获取失败" : "获取中";
}

void Service::worker() {
  int fetchedGen = -1;
  auto lastFetch = std::chrono::steady_clock::now() - std::chrono::hours(1);
  while (!stop_) {
    const bool due = std::chrono::steady_clock::now() - lastFetch > std::chrono::minutes(30);
    if (mode_.load() == kLive && (due || fetchedGen != generation_.load())) {
      fetchedGen = generation_.load();
      lastFetch = std::chrono::steady_clock::now();
      const City& c = kCities[city_.load()];
      char url[256];
      std::snprintf(url, sizeof(url),
                    "https://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f"
                    "&current=temperature_2m,weather_code",
                    double(c.lat), double(c.lon));
      const char* args[] = {"curl", "-s", "-m", "15", url, nullptr};
      SDL_PropertiesID props = SDL_CreateProperties();
      SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, const_cast<char**>(args));
      SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
      SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);  // no console window
      SDL_Process* proc = SDL_CreateProcessWithProperties(props);
      SDL_DestroyProperties(props);
      WeatherKind kind = WeatherKind::Unknown;
      int8_t temp = pixelpetie::kNoTemperature;
      bool ok = false;
      if (proc) {
        size_t size = 0;
        char* out = static_cast<char*>(SDL_ReadProcess(proc, &size, nullptr));
        ok = out && parseOpenMeteo(out, kind, temp);
        SDL_free(out);
        SDL_DestroyProcess(proc);
      }
      std::lock_guard<std::mutex> lock(mu_);
      if (fetchedGen == generation_.load()) {
        if (ok) {
          live_ = kind;
          liveTemp_ = temp;
        }
        failed_ = !ok;
      }
      if (!ok) lastFetch = std::chrono::steady_clock::now() - std::chrono::minutes(25);  // retry in 5 min
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
  }
}

}  // namespace weather
