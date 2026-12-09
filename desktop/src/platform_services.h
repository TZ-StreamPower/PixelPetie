#pragma once
// Store / platform integration seam. Today every call is a no-op.
// When the Steamworks SDK is added (it cannot be committed to a public repo),
// implement these in steam_services.cpp behind a PIXELPETIE_STEAM CMake option.
namespace platform_services {
inline bool init() { return true; }
inline void shutdown() {}
inline void runCallbacks() {}
inline void unlockAchievement(const char* /*apiName*/) {}
}  // namespace platform_services
