// The display swap interval.
//
// sub_82B9C7F8 (the D3D runtime's swap, inlined in the game) reads the device's presentation interval at +13596
// (0 or 1: one vblank, 2: two, 4: three, 0x80000000: immediate) and packs it into the GPU callback that queues the
// front buffer (sub_82B9C648): the vblank handler (sub_82B9C530) shows it once the vblank count reaches the last
// swap's plus that interval. The game sets two vblanks, so at 60 Hz it shows 30 frames a second.
// --fable2_present_interval: 0 keeps the game's own, 1 to 3 swaps every N vblanks. The game's value is logged
// when it changes. The game's own clock does not follow it: its frame time (sub_82B69FA0) counts presents times the
// interval it chose at device creation, so frames come out of time order at 1.
//
// --fable2_game_interval sets that choice itself: sub_82B69978 (device creation) reads the game's video settings
// (r3: +25 vsync, +32 the interval, 1 to 3) and keeps the interval at 83360190 for the clock, the render delay and
// the present parameters. 0 leaves the game's own (2); 1 to 3 is written to +32 before the device is made, vsync on.
//
// --fable2_host_clock puts the game's frame time on the host's clock: sub_82B69FA0 returns base + (presents since the
// base's + 1) * N / R (N at 83360190, R at 83360194, the base and the two counts in the frame it fills with
// sub_82B89960: the base is the QueryPerformanceCounter time of a recorded vblank, which moves at every vblank); the
// override keeps the game's value at its first call and adds the host's time since, never going back, and anchors
// again only when the game's value falls more than a second behind it (a reset of the game's clock; with presents
// faster than the vblank the game's own value runs ahead, which is what this replaces), and forward onto the time base
// when it falls behind that (src/host_clock.h: a first read early in loading left it seconds behind, play never
// started). --fable2_game_immediate
// (only with it) makes the device with vsync off, so presents are not held to the vblank (D3DPRESENT_INTERVAL_IMMEDIATE,
// N = 1). Both are on by default: Fable II renders uncapped; --fable2_game_interval=1 to 3 presents at that interval
// instead, --fable2_game_immediate=false at the game's own (2), --fable2_host_clock=false keeps the game's clock.
#include <rex/cvar.h>
#include <rex/logging.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <cstring>
#include <mutex>
#include <string>

#include <rex/chrono/clock.h>

#include "any360/host/rexglue.h"
#include "host_clock.h"

REXCVAR_DEFINE_INT32(fable2_present_interval, 0, "Fable II",
                     "Vblanks between two swaps: 0 the game's own (2), 1 to 3 that many");
REXCVAR_DEFINE_INT32(fable2_game_interval, 0, "Fable II",
                     "The game's own presentation interval, set before its device is made: 0 its choice (2), 1 to 3");
REXCVAR_DEFINE_BOOL(fable2_host_clock, true, "Fable II",
                    "The game's frame time follows the host's clock instead of its presents times its interval");
REXCVAR_DEFINE_INT32(fable2_host_clock_test_lag_ms, 0, "Fable II",
                     "Test only: the host clock anchors this many ms behind the game's first read (0: off)");
REXCVAR_DEFINE_BOOL(fable2_game_immediate, true, "Fable II",
                    "With fable2_host_clock: the game's device presents without the vblank (false: its interval)");

extern "C" void __imp__sub_82B9C7F8(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_82B69978(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_82B69FA0(PPCContext& __restrict ctx, uint8_t* base);

namespace {

constexpr uint32_t kIntervalOffset = 13596;

std::atomic<uint32_t> g_game_interval{0xFFFFFFFFu};

uint32_t LoadU32(const uint8_t* base, uint32_t address) {
  uint32_t value;
  std::memcpy(&value, base + address, 4);
  return __builtin_bswap32(value);
}

void StoreU32(uint8_t* base, uint32_t address, uint32_t value) {
  value = __builtin_bswap32(value);
  std::memcpy(base + address, &value, 4);
}

struct HostClock {
  std::mutex mutex;
  fable2::HostClockState state;
  int time_base_anchors = 0;
};
HostClock g_clock;

uint32_t DeviceValue(int interval) {
  return interval == 3 ? 4u : uint32_t(interval);
}

}  // namespace

extern "C" void sub_82B9C7F8(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t field = ctx.r3.u32 + kIntervalOffset;
  const uint32_t game = LoadU32(base, field);
  if (g_game_interval.exchange(game, std::memory_order_relaxed) != game)
    REXLOG_INFO("Fable II: the game's presentation interval is now 0x{:X}", game);
  const int interval = REXCVAR_GET(fable2_present_interval);
  if (interval < 1 || interval > 3) {
    __imp__sub_82B9C7F8(ctx, base);
    return;
  }
  StoreU32(base, field, DeviceValue(interval));
  __imp__sub_82B9C7F8(ctx, base);
  StoreU32(base, field, game);
}

extern "C" void sub_82B69978(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t settings = ctx.r3.u32;
  const uint32_t game = LoadU32(base, settings + 32);
  const int interval = REXCVAR_GET(fable2_game_interval);
  REXLOG_INFO("Fable II: the game makes its device with presentation interval {} (vsync {}){}", game,
              base[settings + 25], interval >= 1 && interval <= 3 ? ", set to " + std::to_string(interval) : std::string());
  if (interval >= 1 && interval <= 3) {
    StoreU32(base, settings + 32, uint32_t(interval));
    base[settings + 25] = 1;
  }
  if (REXCVAR_GET(fable2_game_immediate) && !(interval >= 1 && interval <= 3)) {
    if (REXCVAR_GET(fable2_host_clock)) {
      base[settings + 25] = 0;
      REXLOG_INFO("Fable II: the game's device presents immediately (vsync off), its frame time on the host's clock");
    } else {
      REXLOG_WARN("Fable II: fable2_game_immediate needs fable2_host_clock, left off");
    }
  }
  __imp__sub_82B69978(ctx, base);
}

namespace {
std::atomic<uint64_t> g_game_clock_reads{0};
}

namespace {
std::atomic<double> g_game_own{0.0}, g_game_given{0.0};
}

namespace fable2 {
uint64_t GameClockReads() {
  return g_game_clock_reads.load(std::memory_order_relaxed);
}
// The game's own frame time at its last read (sub_82B69FA0), and what it was given (the host clock's, or its own).
double GameClockOwn() { return g_game_own.load(std::memory_order_relaxed); }
double GameClockGiven() { return g_game_given.load(std::memory_order_relaxed); }
}  // namespace fable2

// The time base's seconds now, on the axis of the game's own clock and of its updates' stamps: (count - origin) /
// rate, with the origin and rate the title keeps at 83496EC0 / 83496EC8 (sub_82B89960 makes the game's clock that
// way, sub_82355460 the stamps). Negative while the title has not set them.
double LoadGuestF64(const uint8_t* base, uint32_t address) {
  uint64_t bits;
  std::memcpy(&bits, base + address, 8);
  bits = __builtin_bswap64(bits);
  double value;
  std::memcpy(&value, &bits, 8);
  return value;
}

double TimeBaseSeconds(const uint8_t* base) {
  const double origin = LoadGuestF64(base, 0x83496EC0), rate = LoadGuestF64(base, 0x83496EC8);
  if (!(rate > 1.0) || !(origin > 0.0)) return -1.0;
  // The count the title reads with mftb (REX_QUERY_TIMEBASE in generated/default/fable2_pch.h).
  return (double(rex::chrono::Clock::QueryGuestTickCount()) - origin) / rate;
}

extern "C" void sub_82B69FA0(PPCContext& __restrict ctx, uint8_t* base) {
  g_game_clock_reads.fetch_add(1, std::memory_order_relaxed);
  if (!REXCVAR_GET(fable2_host_clock)) {
    __imp__sub_82B69FA0(ctx, base);
    g_game_own.store(ctx.f1.f64, std::memory_order_relaxed);
    g_game_given.store(ctx.f1.f64, std::memory_order_relaxed);
    return;
  }
  __imp__sub_82B69FA0(ctx, base);
  const double host = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
  const double game = ctx.f1.f64;
  const double time_base = TimeBaseSeconds(base);
  std::lock_guard<std::mutex> lock(g_clock.mutex);
  const double before = g_clock.state.anchored
                            ? g_clock.state.game_at_anchor + (host - g_clock.state.host_at_anchor)
                            : game - REXCVAR_GET(fable2_host_clock_test_lag_ms) / 1000.0;
  fable2::HostClockAnchor anchor;
  const double value = fable2::HostClockRead(g_clock.state, game, host, time_base,
                                             REXCVAR_GET(fable2_host_clock_test_lag_ms) / 1000.0, true, &anchor);
  if (anchor == fable2::HostClockAnchor::kFirst)
    REXLOG_INFO("Fable II: host clock: anchored at the game's first read, its clock at {:.3f} s (time base {:.3f} s), "
                "given {:.3f} s", game, time_base, value);
  else if (anchor == fable2::HostClockAnchor::kGameBehind)
    REXLOG_INFO("Fable II: host clock: the game's clock is at {:.3f} s, the host's at {:.3f} s, anchored again", game,
                before);
  else if (anchor == fable2::HostClockAnchor::kTimeBase && g_clock.time_base_anchors++ < 20)
    REXLOG_INFO("Fable II: host clock: {:.3f} s behind the time base ({:.3f} s; the game's clock {:.3f} s), anchored "
                "there", time_base - before, time_base, game);
  ctx.f1.f64 = value;
  g_game_own.store(game, std::memory_order_relaxed);
  g_game_given.store(value, std::memory_order_relaxed);
}
