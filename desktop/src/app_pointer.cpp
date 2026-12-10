// Lightweight mouse gestures on the desktop pet:
//
//   hover enter / stay / leave   cursor over the pet          看你 / 害羞 / 不舍
//   rub                          wiggle the cursor over it    抚摸（不用按键）
//   click / double click         tap / high five              摸摸 / 击掌
//   long press                   hold the button still        抱抱（3 秒）
//   drag / shake / drop          carry it around              拎起来 / 晃晕 / 放下
//   fling                        release while moving fast    甩出去，撞屏幕边缘会反弹
//   wheel                        scroll over the pet          挠痒痒
//   gaze / startle               cursor elsewhere on screen   视线跟随 / 冲过来会吓一跳
//   follow (opt-in)              cursor far away              小跟班：慢慢走过去
//
// All recognition lives here; the reactions (and how they depend on mood and
// temperament) live in the shared core: PetEngine::onGesture.
#include <cmath>

#include "app.h"

using namespace pixelpetie;

namespace {
constexpr float kDragThreshold = 4.0f;
constexpr uint64_t kLongPressMs = 550;
constexpr uint64_t kDoubleClickMs = 350;
constexpr uint64_t kHoverStayMs = 1500;
constexpr float kRubLegPx = 6.0f;        // minimum travel before a direction change counts
constexpr uint64_t kRubWindowMs = 700;
constexpr float kFlingMinSpeed = 1.1f;   // px per ms at release
constexpr float kFlingFriction = 0.9965f;  // per ms
constexpr float kBounce = 0.55f;
constexpr float kFollowSpeed = 0.12f;    // px per ms
}  // namespace

void App::gesture(Gesture g, int dir, int strength) {
  GestureEvent ev{g, static_cast<int8_t>(dir), static_cast<uint16_t>(strength < 0 ? 0 : strength)};
  const Now n = now();
  engine_.onGesture(ev, n);
  static const bool debug = SDL_getenv("PIXELPETIE_DEBUG_GESTURES") != nullptr;
  static constexpr const char* kNames[] = {"HoverEnter", "HoverStay", "HoverLeave", "Rub", "DoubleClick",
                                           "LongPressStart", "LongPressHold", "LongPressEnd", "DragStart",
                                           "DragShake", "DragEnd", "Fling", "Bump", "Tickle", "Startle", "Gaze"};
  if (debug && g != Gesture::Gaze && g != Gesture::LongPressHold)
    SDL_Log("gesture %s dir=%d strength=%d -> %s", kNames[int(g)], dir, strength,
            sprites::kFrameNames[int(engine_.frame(n))]);
}

SDL_Rect App::usableBounds() const {
  SDL_Rect r{0, 0, 1920, 1080};
  SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(window_), &r);
  return r;
}

bool App::handlePointerEvent(const SDL_Event& e) {
  const uint64_t t = SDL_GetTicks();
  switch (e.type) {
    case SDL_EVENT_WINDOW_MOUSE_ENTER: {
      if (mouseDown_) break;
      float mx = 0, my = 0;
      SDL_GetMouseState(&mx, &my);
      hovering_ = true;
      hoverStaySent_ = false;
      hoverSinceMs_ = t;
      lastLocalX_ = mx;
      rubReversals_ = 0;
      rubDir_ = 0;
      gesture(Gesture::HoverEnter, mx < float(petPx()) / 2 ? -1 : 1);
      return true;
    }
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
      if (hovering_ && !mouseDown_) gesture(Gesture::HoverLeave, lastLocalX_ < float(petPx()) / 2 ? -1 : 1);
      hovering_ = false;
      return true;

    case SDL_EVENT_MOUSE_WHEEL:
      gesture(Gesture::Tickle);
      return true;

    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
      if (SDL_getenv("PIXELPETIE_DEBUG_GESTURES")) SDL_Log("button down %d", int(e.button.button));
      if (e.button.button != SDL_BUTTON_LEFT) return false;
      const SDL_FPoint p{e.button.x, e.button.y};
      const SDL_FRect btn = menuButtonRect();
      const bool wasOpen = menu_.isOpen();
      mouseDown_ = true;
      dragging_ = false;
      longPress_ = false;
      flinging_ = false;
      following_ = false;
      pressMs_ = t;
      pressOnButton_ = settings_.showMenuButton && SDL_PointInRectFloat(&p, &btn);
      if (wasOpen) {
        menu_.close();
        if (pressOnButton_) mouseDown_ = false;  // the button toggles: this click only closes
      }
      SDL_GetGlobalMouseState(&pressX_, &pressY_);
      SDL_GetWindowPosition(window_, &winStartX_, &winStartY_);
      lastDragGX_ = pressX_;
      lastDragGY_ = pressY_;
      lastDragMs_ = t;
      dragVX_ = dragVY_ = 0;
      shakeReversals_ = 0;
      shakeDir_ = 0;
      return true;
    }

    case SDL_EVENT_MOUSE_MOTION: {
      if (mouseDown_) {
        if (settings_.lockPosition || pressOnButton_ || longPress_) return true;
        float gx, gy;
        SDL_GetGlobalMouseState(&gx, &gy);
        const float dx = gx - pressX_, dy = gy - pressY_;
        if (!dragging_ && dx * dx + dy * dy > kDragThreshold * kDragThreshold) {
          dragging_ = true;
          gesture(Gesture::DragStart);
        }
        if (dragging_) {
          SDL_SetWindowPosition(window_, winStartX_ + int(dx), winStartY_ + int(dy));
          // Smoothed velocity for flinging + shake detection.
          const float dt = float(t > lastDragMs_ ? t - lastDragMs_ : 1);
          const float vx = (gx - lastDragGX_) / dt, vy = (gy - lastDragGY_) / dt;
          dragVX_ = dragVX_ * 0.6f + vx * 0.4f;
          dragVY_ = dragVY_ * 0.6f + vy * 0.4f;
          lastDragGX_ = gx;
          lastDragGY_ = gy;
          lastDragMs_ = t;
          const int dir = vx > 1.5f ? 1 : (vx < -1.5f ? -1 : 0);
          if (dir != 0 && dir != shakeDir_) {
            if (t - shakeWindowMs_ > 600) shakeReversals_ = 0;
            shakeWindowMs_ = t;
            if (shakeDir_ != 0 && ++shakeReversals_ >= 3) gesture(Gesture::DragShake, 0, shakeReversals_ - 2);
            shakeDir_ = dir;
          }
        }
        return true;
      }
      // Rubbing: back-and-forth over the pet without a button.
      if (!hovering_) return false;
      const float x = e.motion.x;
      const float d = x - lastLocalX_;
      lastLocalX_ = x;
      const int dir = d > 0.5f ? 1 : (d < -0.5f ? -1 : 0);
      if (dir == 0) return true;
      if (dir == rubDir_) {
        rubTravel_ += std::fabs(d);
      } else {
        if (rubDir_ != 0 && rubTravel_ >= kRubLegPx) {
          if (t - rubWindowMs_ > kRubWindowMs) rubReversals_ = 0;
          rubWindowMs_ = t;
          if (++rubReversals_ >= 2) gesture(Gesture::Rub, dir, rubReversals_);
        }
        rubDir_ = dir;
        rubTravel_ = std::fabs(d);
      }
      return true;
    }

    case SDL_EVENT_MOUSE_BUTTON_UP: {
      if (SDL_getenv("PIXELPETIE_DEBUG_GESTURES"))
        SDL_Log("button up %d drag=%d v=%.2f,%.2f age=%d", int(e.button.button), int(dragging_), double(dragVX_),
                double(dragVY_), int(t - lastDragMs_));
      if (e.button.button != SDL_BUTTON_LEFT || !mouseDown_) return false;
      if (dragging_) {
        const float speed = std::sqrt(dragVX_ * dragVX_ + dragVY_ * dragVY_);
        if (settings_.fling && !settings_.lockPosition && speed >= kFlingMinSpeed && t - lastDragMs_ < 80) {
          gesture(Gesture::Fling, 0, int(speed * 100));
          startFling(dragVX_, dragVY_);
        } else {
          gesture(Gesture::DragEnd);
          rememberPosition();
        }
      } else if (pressOnButton_) {
        openMenu();
      } else if (longPress_) {
        gesture(Gesture::LongPressEnd);
      } else {
        engine_.onInput({InputKind::Touch}, now());  // clicked = petting
        const float dx = e.button.x - lastClickX_, dy = e.button.y - lastClickY_;
        if (t - lastClickUpMs_ < kDoubleClickMs && dx * dx + dy * dy < 64) {
          gesture(Gesture::DoubleClick);
          lastClickUpMs_ = 0;
        } else {
          lastClickUpMs_ = t;
        }
        lastClickX_ = e.button.x;
        lastClickY_ = e.button.y;
      }
      mouseDown_ = false;
      pressOnButton_ = false;
      dragging_ = false;
      longPress_ = false;
      return true;
    }
    default:
      break;
  }
  return false;
}

void App::startFling(float vx, float vy) {
  int wx = 0, wy = 0;
  SDL_GetWindowPosition(window_, &wx, &wy);
  flinging_ = true;
  flingX_ = float(wx);
  flingY_ = float(wy);
  const float cap = 4.0f;  // px per ms
  flingVX_ = vx > cap ? cap : (vx < -cap ? -cap : vx);
  flingVY_ = vy > cap ? cap : (vy < -cap ? -cap : vy);
  lastPhysicsMs_ = SDL_GetTicks();
}

void App::tickFling(uint64_t t) {
  if (!flinging_) return;
  const float dt = float(t - lastPhysicsMs_ > 50 ? 50 : t - lastPhysicsMs_);
  lastPhysicsMs_ = t;
  flingX_ += flingVX_ * dt;
  flingY_ += flingVY_ * dt;
  const float k = std::pow(kFlingFriction, dt);
  flingVX_ *= k;
  flingVY_ *= k;
  const SDL_Rect b = usableBounds();
  const float w = float(petPx()), h = float(petPx() + hudPx());
  bool bumped = false;
  const float speedBefore = std::fabs(flingVX_) + std::fabs(flingVY_);
  if (flingX_ < float(b.x)) flingX_ = float(b.x), flingVX_ = -flingVX_ * kBounce, bumped = true;
  if (flingX_ + w > float(b.x + b.w)) flingX_ = float(b.x + b.w) - w, flingVX_ = -flingVX_ * kBounce, bumped = true;
  if (flingY_ < float(b.y)) flingY_ = float(b.y), flingVY_ = -flingVY_ * kBounce, bumped = true;
  if (flingY_ + h > float(b.y + b.h)) flingY_ = float(b.y + b.h) - h, flingVY_ = -flingVY_ * kBounce, bumped = true;
  if (bumped && speedBefore > 0.3f) gesture(Gesture::Bump);
  SDL_SetWindowPosition(window_, int(flingX_), int(flingY_));
  if (std::fabs(flingVX_) + std::fabs(flingVY_) < 0.05f) {
    flinging_ = false;
    rememberPosition();
  }
}

void App::tickFollow(uint64_t t, float gx, float gy) {
  if (!settings_.followCursor || settings_.lockPosition || mouseDown_ || flinging_ || menu_.isOpen() ||
      engine_.asleep(now())) {
    if (following_) rememberPosition();
    following_ = false;
    lastPhysicsMs_ = t;
    return;
  }
  int wx = 0, wy = 0;
  SDL_GetWindowPosition(window_, &wx, &wy);
  const float cx = float(wx) + float(petPx()) / 2, cy = float(wy) + float(petPx()) / 2;
  const float dx = gx - cx, dy = gy - cy;
  const float dist = std::sqrt(dx * dx + dy * dy);
  const float start = float(petPx()) * 3.0f, stop = float(petPx()) * 1.6f;
  if (!following_ && dist > start) {
    following_ = true;
    flingX_ = float(wx);
    flingY_ = float(wy);
    lastPhysicsMs_ = t;
  }
  if (!following_) return;
  if (dist < stop) {
    following_ = false;
    rememberPosition();
    return;
  }
  const float dt = float(t - lastPhysicsMs_ > 50 ? 50 : t - lastPhysicsMs_);
  lastPhysicsMs_ = t;
  flingX_ += dx / dist * kFollowSpeed * dt;
  flingY_ += dy / dist * kFollowSpeed * dt;
  SDL_SetWindowPosition(window_, int(flingX_), int(flingY_));
  gesture(Gesture::Gaze, dx < 0 ? -1 : 1);
}

void App::tickPointer() {
  if (settings_.hidden) return;
  const uint64_t t = SDL_GetTicks();

  // Long press: held still on the pet (not on the menu button).
  if (mouseDown_ && !dragging_ && !pressOnButton_ && t - pressMs_ >= kLongPressMs) {
    if (!longPress_) {
      longPress_ = true;
      lastHoldSentMs_ = t;
      gesture(Gesture::LongPressStart);
    } else if (t - lastHoldSentMs_ >= 100) {
      lastHoldSentMs_ = t;
      gesture(Gesture::LongPressHold, 0, int((t - pressMs_) / 100));
    }
  }
  if (hovering_ && !mouseDown_ && !hoverStaySent_ && t - hoverSinceMs_ >= kHoverStayMs) {
    hoverStaySent_ = true;
    gesture(Gesture::HoverStay);
  }
  tickFling(t);

  // The cursor elsewhere on screen: gaze following and startle.
  float gx = 0, gy = 0;
  SDL_GetGlobalMouseState(&gx, &gy);
  int wx = 0, wy = 0;
  SDL_GetWindowPosition(window_, &wx, &wy);
  const float cx = float(wx) + float(petPx()) / 2, cy = float(wy) + float(petPx()) / 2;
  const float dx = gx - cx, dy = gy - cy;
  const float dist = std::sqrt(dx * dx + dy * dy);
  const bool moved = lastGX_ >= 0 && (std::fabs(gx - lastGX_) + std::fabs(gy - lastGY_) > 3.0f);
  lastGX_ = gx;
  lastGY_ = gy;
  if (moved && t - lastActiveMs_ >= 1000) {  // cursor moving = you're at the computer (no hook needed)
    lastActiveMs_ = t;
    engine_.onOwnerActive(now());
  }
  if (moved && !hovering_ && !mouseDown_ && settings_.gazeFollow && t - lastGazeMs_ >= 250) {
    lastGazeMs_ = t;
    const float side = float(petPx()) * 0.6f;
    gesture(Gesture::Gaze, dx < -side ? -1 : (dx > side ? 1 : 0));
  }
  // Startle: the cursor was far away ~150 ms ago and is now right next to the pet.
  if (t - lastFarSampleMs_ >= 25) {
    lastFarSampleMs_ = t;
    farDist_[farIdx_] = dist;
    farIdx_ = (farIdx_ + 1) % 8;
    const float then = farDist_[farIdx_];  // oldest sample, ~175 ms ago
    if (!mouseDown_ && then > float(petPx()) * 3.0f && dist < float(petPx()) * 1.1f) {
      gesture(Gesture::Startle);
      for (float& f : farDist_) f = dist;  // one jump, one startle
    }
  }
  if (!flinging_) tickFollow(t, gx, gy);
}

void App::syncWorld() {
  const uint64_t t = SDL_GetTicks();
  if (t - lastWorldSyncMs_ < 1000 && lastWorldSyncMs_ != 0) return;
  lastWorldSyncMs_ = t;
  weather_.configure(settings_.weatherMode, settings_.weatherCity);
  WorldInfo w = weather_.current();
  w.reminders = settings_.reminders;
  w.doNotDisturb = settings_.doNotDisturb;
  engine_.setWorld(w);
}
