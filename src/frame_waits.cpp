// Two waits in the game's own code that spin a host core.
//
// Occlusion results: each visible object (houses, props, people) has an occlusion query, read two steps after it
// was issued (sub_82192640 swaps the two lists, sub_8220BCF8 walks one). sub_8220BDD8, here in native code, reads
// one entry's result: nothing when its word's top bit is set (answer: drawn), else GetData (sub_8220BE78, the D3D
// runtime's, inlined in the game) until it answers S_OK, then the passed share of the samples (0-100) into bits
// 19-25 of the entry's word, and drawn when any sample passed. --fable2_query_wait: 0 retries at once as the game
// does, 1 yields the thread between two tries, 2 sleeps until the GPU's progress moves (at most 1 ms).
//
// The fixed-step game loop (sub_82276C30) yields (sub_82CBD098, NtYieldExecution) while no tick is due.
// --fable2_tick_sleep_us: 0 yields as the game does, N sleeps N microseconds there instead.
//
// --fable2_wait_stats logs, every 5 s, the results read, the tries that found them not ready, and the time spent
// waiting for them.
#include <rex/cvar.h>
#include <rex/logging.h>

#include <atomic>
#include <chrono>
#include <cstring>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#endif

#include "any360/host/rexglue.h"

REXCVAR_DEFINE_INT32(fable2_query_wait, 2, "Fable II",
                     "Occlusion result wait: 0 spins (the game's own), 1 yields, 2 (default) sleeps on the GPU's progress");
REXCVAR_DEFINE_INT32(fable2_tick_sleep_us, 0, "Fable II",
                     "Game loop between two ticks: 0 yields (the game's own), N sleeps N microseconds");
REXCVAR_DEFINE_BOOL(fable2_wait_stats, false, "Fable II",
                    "Log the occlusion results read and the time waited for them every 5 s");

extern "C" void sub_8220BE78(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_82CBD098(PPCContext& __restrict ctx, uint8_t* base);

namespace {

using Clock = std::chrono::steady_clock;

std::atomic<uint64_t> g_results{0}, g_not_ready{0}, g_wait_ns{0};
std::atomic<int64_t> g_stats_since{0};

void LogStats() {
  const int64_t now = Clock::now().time_since_epoch().count();
  int64_t since = g_stats_since.load(std::memory_order_relaxed);
  if (since == 0) {
    g_stats_since.compare_exchange_strong(since, now);
    return;
  }
  const double seconds = std::chrono::duration<double>(Clock::duration(now - since)).count();
  if (seconds < 5.0 || !g_stats_since.compare_exchange_strong(since, now)) return;
  const uint64_t results = g_results.exchange(0), not_ready = g_not_ready.exchange(0), wait_ns = g_wait_ns.exchange(0);
  REXLOG_INFO("Fable II: occlusion results {:.0f} a second, {:.0f} tries not ready a second, {:.1f} ms a second waited",
              results / seconds, not_ready / seconds, wait_ns / 1e6 / seconds);
}

void SleepMicroseconds(int us) {
#ifdef _WIN32
  thread_local HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                                     TIMER_ALL_ACCESS);
  if (timer) {
    LARGE_INTEGER due;
    due.QuadPart = -int64_t(us) * 10;
    if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) {
      WaitForSingleObject(timer, INFINITE);
      return;
    }
  }
#endif
  std::this_thread::sleep_for(std::chrono::microseconds(us));
}

uint32_t LoadU32(const uint8_t* base, uint32_t address) {
  uint32_t value;
  std::memcpy(&value, base + address, 4);
  return __builtin_bswap32(value);
}

void StoreU32(uint8_t* base, uint32_t address, uint32_t value) {
  value = __builtin_bswap32(value);
  std::memcpy(base + address, &value, 4);
}

}  // namespace

extern "C" void sub_8220BDD8(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t entry = ctx.r3.u32;
  if (LoadU32(base, entry) & 0x80000000u) {
    ctx.r3.u64 = 1;
    return;
  }
  const bool stats = REXCVAR_GET(fable2_wait_stats);
  const int mode = REXCVAR_GET(fable2_query_wait);
  const auto start = stats ? Clock::now() : Clock::time_point{};
  const uint64_t caller_lr = ctx.lr;
  const uint32_t caller_sp = ctx.r1.u32;
  const uint32_t sp = caller_sp - 112;
  StoreU32(base, sp, caller_sp);
  ctx.r1.u64 = sp;
  const uint32_t result = sp + 80;
  for (;;) {
    const uint64_t seen = mode == 2 ? any360::host::rexglue::GpuProgress() : 0;
    ctx.r3.u64 = LoadU32(base, entry + 4);
    ctx.r4.u64 = result;
    ctx.r5.u64 = 16;
    ctx.r6.u64 = 0;
    ctx.lr = 0x8220BE28;
    sub_8220BE78(ctx, base);
    if (ctx.r3.u32 == 0) break;
    if (stats) g_not_ready.fetch_add(1, std::memory_order_relaxed);
    if (mode == 1) {
      std::this_thread::yield();
    } else if (mode == 2) {
      any360::host::rexglue::WaitGpuProgress(seen, 1000);
    }
  }
  const uint32_t visible = LoadU32(base, result), passed = LoadU32(base, result + 4), total = LoadU32(base, result + 12);
  if (total != 0) {
    const uint32_t percent = uint32_t(passed * 100u) / total;
    StoreU32(base, entry, (LoadU32(base, entry) & ~0x03F80000u) | ((percent << 19) & 0x03F80000u));
  }
  ctx.r1.u64 = caller_sp;
  ctx.lr = caller_lr;
  ctx.r3.u64 = visible != 0 ? 1 : 0;
  if (stats) {
    g_results.fetch_add(1, std::memory_order_relaxed);
    g_wait_ns.fetch_add(uint64_t(std::chrono::nanoseconds(Clock::now() - start).count()), std::memory_order_relaxed);
    LogStats();
  }
}

extern "C" void sub_82CBD098(PPCContext& __restrict ctx, uint8_t* base) {
  const int us = REXCVAR_GET(fable2_tick_sleep_us);
  if (us <= 0 || ctx.lr != 0x8227720C) {
    __imp__sub_82CBD098(ctx, base);
    return;
  }
  SleepMicroseconds(us);
  ctx.r3.u64 = 1;
}
