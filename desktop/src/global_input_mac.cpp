// macOS: listen-only CGEventTap. Requires the user to grant
// "Input Monitoring" (System Settings > Privacy & Security). If not granted,
// CGEventTapCreate returns NULL and we fall back to window-focus input.
#include <ApplicationServices/ApplicationServices.h>

#include <atomic>

#include "global_input.h"

namespace global_input {
namespace {
CFMachPortRef g_tap = nullptr;
CFRunLoopSourceRef g_src = nullptr;
std::atomic<uint32_t> g_keys{0};
std::atomic<uint32_t> g_clicks{0};

CGEventRef tapCallback(CGEventTapProxy, CGEventType type, CGEventRef event, void*) {
  switch (type) {
    case kCGEventKeyDown:
      if (!CGEventGetIntegerValueField(event, kCGKeyboardEventAutorepeat))
        g_keys.fetch_add(1, std::memory_order_relaxed);
      break;
    case kCGEventLeftMouseDown:
    case kCGEventRightMouseDown:
    case kCGEventOtherMouseDown:
      g_clicks.fetch_add(1, std::memory_order_relaxed);
      break;
    case kCGEventTapDisabledByTimeout:
    case kCGEventTapDisabledByUserInput:
      if (g_tap) CGEventTapEnable(g_tap, true);
      break;
    default:
      break;
  }
  return event;
}
}  // namespace

bool start() {
  const CGEventMask mask = CGEventMaskBit(kCGEventKeyDown) | CGEventMaskBit(kCGEventLeftMouseDown) |
                           CGEventMaskBit(kCGEventRightMouseDown) |
                           CGEventMaskBit(kCGEventOtherMouseDown);
  g_tap = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap, kCGEventTapOptionListenOnly,
                           mask, tapCallback, nullptr);
  if (!g_tap) return false;
  g_src = CFMachPortCreateRunLoopSource(kCFAllocatorDefault, g_tap, 0);
  CFRunLoopAddSource(CFRunLoopGetMain(), g_src, kCFRunLoopCommonModes);
  CGEventTapEnable(g_tap, true);
  return true;
}

void stop() {
  if (g_src) {
    CFRunLoopRemoveSource(CFRunLoopGetMain(), g_src, kCFRunLoopCommonModes);
    CFRelease(g_src);
  }
  if (g_tap) CFRelease(g_tap);
  g_src = nullptr;
  g_tap = nullptr;
}

uint32_t takeKeyPresses() { return g_keys.exchange(0); }
uint32_t takeMouseClicks() { return g_clicks.exchange(0); }
const char* status() {
  return g_tap ? "global input: on" : "global input: grant Input Monitoring permission";
}
}  // namespace global_input
