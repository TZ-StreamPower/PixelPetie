#pragma once
// CoreS3 user interface: a bottom tab bar (家 / 喂食 / 专注 / 装扮 / 成就) and one
// page per tab. Pure drawing + touch logic; game rules live in the shared core.
#include <M5Unified.h>

#include "pixelpetie/pixelpetie.h"

namespace ui {

enum class Page : uint8_t { Home, Feed, Focus, Dress, Achievements, Count };
// Overlays on the home tab.
enum class HomeMode : uint8_t { Scene, ScenePicker, Emotes };

struct Context {
  pixelpetie::PetEngine& engine;
  pixelpetie::SceneView view;  // current home scene, lighting, weather
  pixelpetie::Now now;
};

class Ui {
 public:
  explicit Ui(M5Canvas& canvas) : c_(canvas) {}
  bool begin(int width, int height);  // allocates layer caches
  void render(const Context& ctx);
  void handleTouch(Context& ctx, const m5::touch_detail_t& t);
  void toast(const String& text, uint32_t ms = 2500);
  void cycleLightingOverride();
  int lightingOverride() const { return lightingOverride_; }
  void setLightingOverride(int v) { lightingOverride_ = v; }

 private:
  // pages
  void drawHome(const Context& ctx);
  void drawFeed(const Context& ctx);
  void drawFocus(const Context& ctx);
  void drawDress(const Context& ctx);
  void drawAchievements(const Context& ctx);
  void touchHome(Context& ctx, const m5::touch_detail_t& t);
  void touchFeed(Context& ctx, const m5::touch_detail_t& t);
  void touchFocus(Context& ctx, const m5::touch_detail_t& t);
  void touchDress(Context& ctx, const m5::touch_detail_t& t);
  void touchAchievements(Context& ctx, const m5::touch_detail_t& t);
  void drawScenePicker(const Context& ctx);
  void touchScenePicker(Context& ctx, const m5::touch_detail_t& t);
  void drawEmotes(const Context& ctx);
  void touchEmotes(Context& ctx, const m5::touch_detail_t& t);
  void rebuildThumbs(const Context& ctx);

  // widgets
  void drawTabBar();
  void drawHeader(const Context& ctx, const char* title, int pages);
  void drawPetCard(const Context& ctx, int x, int y, int w, int h);
  void drawBar(int x, int y, int w, int h, float frac, uint16_t fill);
  void drawButton(int x, int y, int w, int h, const char* label, bool primary, bool enabled = true);
  void drawToast();
  void rebuildSceneCache(const Context& ctx);
  bool headerArrowHit(int x, int y, int pages);

  M5Canvas& c_;
  M5Canvas bg_{&c_};
  M5Canvas fg_{&c_};
  M5Canvas thumbs_{&c_};  // scene picker thumbnails, rebuilt per page
  bool thumbsOk_ = false;
  int thumbsPage_ = -1;
  bool cacheOk_ = false;
  bool cacheValid_ = false;
  pixelpetie::SceneView cached_{};
  uint8_t cachedDecor_[pixelpetie::kDecorSlots] = {};

  int w_ = 320, h_ = 240;
  Page page_ = Page::Home;
  int pageIndex_ = 0;      // pagination inside a tab
  HomeMode homeMode_ = HomeMode::Scene;
  int pickerPage_ = 0;
  int emoteSelected_ = -1;
  int dressCategory_ = 0;  // 0 = species, 1 = skins, 2..5 = accessory slots, 6 = home decor
  int decorSlot_ = 0;      // index within the current scene's slots
  int selectedBadge_ = 0;
  int lightingOverride_ = -1;
  uint32_t pressStartMs_ = 0;
  uint32_t lastTapMs_ = 0;
  bool longPress_ = false;
  int arrowX_ = -1;  // header pagination arrows, set while drawing
  String toast_;
  uint32_t toastUntil_ = 0;
};

}  // namespace ui
