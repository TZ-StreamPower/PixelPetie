// Windows: low-level hooks. Callbacks run on the thread that installed them,
// which must pump messages; SDL's event loop on the main thread does that.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <atomic>

#include "global_input.h"

namespace global_input {
namespace {
HHOOK g_kb = nullptr;
HHOOK g_mouse = nullptr;
std::atomic<uint32_t> g_keys{0};
std::atomic<uint32_t> g_clicks{0};

LRESULT CALLBACK keyboardProc(int code, WPARAM wParam, LPARAM lParam) {
  if (code == HC_ACTION && (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)) {
    const auto* info = reinterpret_cast<const KBDLLHOOKSTRUCT*>(lParam);
    // Ignore auto-repeat? LL hooks cannot tell directly; injected events are skipped.
    if (!(info->flags & LLKHF_INJECTED)) g_keys.fetch_add(1, std::memory_order_relaxed);
  }
  return CallNextHookEx(nullptr, code, wParam, lParam);
}

LRESULT CALLBACK mouseProc(int code, WPARAM wParam, LPARAM lParam) {
  if (code == HC_ACTION &&
      (wParam == WM_LBUTTONDOWN || wParam == WM_RBUTTONDOWN || wParam == WM_MBUTTONDOWN)) {
    const auto* info = reinterpret_cast<const MSLLHOOKSTRUCT*>(lParam);
    if (!(info->flags & LLMHF_INJECTED)) g_clicks.fetch_add(1, std::memory_order_relaxed);
  }
  return CallNextHookEx(nullptr, code, wParam, lParam);
}
}  // namespace

bool start() {
  HINSTANCE inst = GetModuleHandleW(nullptr);
  g_kb = SetWindowsHookExW(WH_KEYBOARD_LL, keyboardProc, inst, 0);
  g_mouse = SetWindowsHookExW(WH_MOUSE_LL, mouseProc, inst, 0);
  return g_kb != nullptr;
}

void stop() {
  if (g_kb) UnhookWindowsHookEx(g_kb);
  if (g_mouse) UnhookWindowsHookEx(g_mouse);
  g_kb = g_mouse = nullptr;
}

uint32_t takeKeyPresses() { return g_keys.exchange(0); }
uint32_t takeMouseClicks() { return g_clicks.exchange(0); }
const char* status() { return g_kb ? "global input: on" : "global input: hook failed"; }
}  // namespace global_input
