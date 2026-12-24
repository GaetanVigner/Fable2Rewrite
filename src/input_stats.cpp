// Who reads the controller, and how often.
//
// sub_822B2D60 is the game's one call of XamInputGetState (r4 = 1). --fable2_input_stats logs, every 5 s, its calls
// a second by return address and by host thread, so they can be set against the game loop's 30 ticks a second and
// the frames drawn.
#include <rex/cvar.h>
#include <rex/logging.h>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <thread>

#include "any360/host/rexglue.h"

REXCVAR_DEFINE_BOOL(fable2_input_stats, false, "Fable II",
                    "Log the controller reads a second by caller and by thread every 5 s");

extern "C" void __imp__sub_822B2D60(PPCContext& __restrict ctx, uint8_t* base);

namespace {

using Clock = std::chrono::steady_clock;

std::mutex g_mutex;
std::map<uint32_t, uint64_t> g_by_caller;
std::map<size_t, uint64_t> g_by_thread;
Clock::time_point g_since{};

void Count(uint32_t caller) {
  const size_t thread = std::hash<std::thread::id>{}(std::this_thread::get_id());
  std::lock_guard<std::mutex> lock(g_mutex);
  ++g_by_caller[caller];
  ++g_by_thread[thread];
  const auto now = Clock::now();
  if (g_since == Clock::time_point{}) g_since = now;
  const double seconds = std::chrono::duration<double>(now - g_since).count();
  if (seconds < 5.0) return;
  std::string callers, threads;
  char text[48];
  for (const auto& [lr, n] : g_by_caller) {
    std::snprintf(text, sizeof(text), " %08X %.1f", lr, n / seconds);
    callers += text;
  }
  int i = 0;
  for (const auto& [id, n] : g_by_thread) {
    std::snprintf(text, sizeof(text), " #%d %.1f", i++, n / seconds);
    threads += text;
  }
  REXLOG_INFO("Fable II: controller reads a second by caller:{}; by thread:{}", callers, threads);
  g_by_caller.clear();
  g_by_thread.clear();
  g_since = now;
}

}  // namespace

extern "C" void sub_822B2D60(PPCContext& __restrict ctx, uint8_t* base) {
  if (REXCVAR_GET(fable2_input_stats)) Count(uint32_t(ctx.lr));
  __imp__sub_822B2D60(ctx, base);
}
