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
// --fable2_tick_wait sleeps there until shortly before the next tick is due, then lets the loop read the time
// itself (off until verified); within that margin it yields the host thread directly, not through the guest's
// NtYieldExecution, whose spin pacer sleeps about 30 ms at times on this loop's yields
// (--fable2_tick_host_yield=false keeps the guest's). The loop holds its tick
// state in registers at that call: f31 the seconds since the time base, f26 those at its start, f25 its ticks a
// second, r23 the tick it started from and r28 the last tick run; the next tick is due once
// f31 >= f26 + (r28 + 1 - r23) / f25. It sleeps (any360::sys::PreciseSleep) to kTickMargin before that, and only
// when at least kTickMargin + kTickMinSleep is left; otherwise it yields.
// With --fable2_wait_stats the ticks between two waits are counted either way (more than one: ticks run late),
// and so is each tick's lateness: the return of the last wait before it, after the time it was due.
// It also logs how the loop's time (f31) moves between two waits against the host's time, how often the game's
// clock (sub_82B69FA0) is read between them, and why a wait did not sleep (tick due, too little left, over 1 s).
// And the other yields (sub_82CBD098 from other places, sub_82CC2028 SleepEx with 0 ms) for each return address and
// the one above it: calls and time a second, the longest wait (calls from one place less than 1 ms apart); a wait past
// 50 ms logs its thread, the owner words at 83360188 / 8336018C (sub_82B69098 waits for -1 there) and the critical
// section at 834A5CE0 that guards them (its lock count and owner).
//
// The render thread (sub_822E0508) takes, once a frame drawn, the newest frame the game loop published into a ring
// (sub_822943E8 at 0x822E065C: the ring's +64, the slot before its write position +24). --fable2_frame_stats logs,
// every 5 s, the frames drawn on a slot new since the last frame and those drawn again on the same slot.
//
// --fable2_render_time_stats logs, every 5 s, the time the frames are drawn for (sub_821C38C8's f1): how far it
// moves a second of the host's clock, and its smallest and largest step between two frames.
//
// --fable2_wait_stats logs, every 5 s, the results read, the tries that found them not ready, and the time spent
// waiting for them.
#include <rex/cvar.h>
#include <rex/logging.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <mutex>
#include <string>
#include <thread>

#include "any360/host/rexglue.h"
#include "any360/sys/spin_pacer.h"

namespace fable2 {
uint64_t GameClockReads();
std::string ThreadSnapshot();
uint64_t ProcessPageFaults();
double FreeMemoryGB();
}

REXCVAR_DEFINE_INT32(fable2_query_wait, 2, "Fable II",
                     "Occlusion result wait: 0 spins (the game's own), 1 yields, 2 (default) sleeps on the GPU's progress");
REXCVAR_DEFINE_INT32(fable2_tick_sleep_us, 0, "Fable II",
                     "Game loop between two ticks: 0 yields (the game's own), N sleeps N microseconds");
REXCVAR_DEFINE_BOOL(fable2_tick_wait, false, "Fable II",
                    "Game loop between two ticks: sleep until shortly before the next tick is due");
REXCVAR_DEFINE_BOOL(fable2_tick_host_yield, false, "Fable II",
                    "Tick wait within its margin: yield the host thread (true) or the guest's NtYieldExecution (false)");
REXCVAR_DEFINE_BOOL(fable2_frame_stats, false, "Fable II",
                    "Log the frames drawn on a new frame of the game loop and those drawn again on the same one");
REXCVAR_DEFINE_BOOL(fable2_late_tick_threads, false, "Fable II",
                    "With each late tick logged, the threads running and ready when its sleep came back late and at the "
                    "next wait");
REXCVAR_DEFINE_BOOL(fable2_render_time_stats, false, "Fable II",
                    "Log the render time the draws are asked for: its advance a second and its steps, every 5 s");
REXCVAR_DEFINE_BOOL(fable2_wait_stats, false, "Fable II",
                    "Log the occlusion results read and the time waited for them every 5 s");

extern "C" void sub_8220BE78(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_82CBD098(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_82CC2028(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_822943E8(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_821C38C8(PPCContext& __restrict ctx, uint8_t* base);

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
  if (!any360::sys::PreciseSleep(std::chrono::microseconds(us)))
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

namespace {

constexpr auto kTickMargin = std::chrono::microseconds(2000), kTickMinSleep = std::chrono::microseconds(500);

std::atomic<uint64_t> g_sleep_over[4]{};
std::atomic<uint64_t> g_tick_waits{0}, g_tick_sleeps{0}, g_tick_slept_ns{0}, g_ticks_one{0}, g_ticks_late{0};
std::atomic<uint32_t> g_ticks_most{0};
uint32_t g_last_tick = 0;
bool g_has_last_tick = false;
Clock::time_point g_last_due{}, g_last_return{}, g_last_call{};
int64_t g_last_sleep_ns = -1;
uint32_t g_late_logged = 0;
std::mutex g_wake_mutex;
std::string g_wake_snapshot;
uint64_t g_late_count = 0, g_late_ns = 0, g_late_most_ns = 0, g_late_over_ms = 0;
std::atomic<int64_t> g_tick_since{0};

struct LoopClock {
  bool has = false;
  double loop = 0;
  Clock::time_point host{};
  uint64_t reads = 0;
  uint64_t waits = 0, unchanged = 0, moved = 0, left_due = 0, left_short = 0, left_far = 0;
  double loop_sum = 0, loop_most = 0, host_sum = 0, host_most = 0;
  uint64_t read_sum = 0;
};
LoopClock g_loop_clock;

struct YieldSite {
  std::atomic<uint64_t> lr{0};
  std::atomic<uint64_t> calls{0}, ns{0}, longest_ns{0};
};
YieldSite g_yield_sites[24];
std::atomic<uint64_t> g_yield_other{0};
std::atomic<uint32_t> g_long_waits_logged{0};

struct YieldRun {
  int site = -2;
  Clock::time_point start{}, last{};
  uint32_t owner = 0, owner_next = 0;
  std::string section;
  std::string ring;
  bool logged = false;
};
thread_local YieldRun t_yield_run;

int YieldSiteOf(uint64_t key) {
  for (int i = 0; i < int(std::size(g_yield_sites)); ++i) {
    YieldSite& site = g_yield_sites[i];
    uint64_t seen = site.lr.load(std::memory_order_relaxed);
    if (seen == 0 && site.lr.compare_exchange_strong(seen, key)) seen = key;
    if (seen == key) return i;
  }
  return -1;
}

uint64_t YieldKey(const PPCContext& ctx, const uint8_t* base, bool sleep) {
  const uint32_t frame = LoadU32(base, ctx.r1.u32);
  const uint32_t above = frame >= 0x70000000u && frame < 0x80000000u ? LoadU32(base, frame - 8) : 0;
  return (sleep ? 1ull << 63 : 0) | (uint64_t(uint32_t(ctx.lr)) << 32) | above;
}

constexpr uint32_t kDeviceOwner = 0x83360188, kDeviceOwnerNext = 0x8336018C;
constexpr uint32_t kOwnerSection = 0x834A5CE0;

std::string SectionText(const uint8_t* base) {
  int32_t count;
  uint32_t owner;
  std::memcpy(&count, base + kOwnerSection + 16, 4);
  std::memcpy(&owner, base + kOwnerSection + 24, 4);
  char text[96];
  std::snprintf(text, sizeof(text), "section 834A5CE0 lock count %d, owner %08X (%08X swapped)", count, owner,
                __builtin_bswap32(owner));
  return text;
}

// The game-to-render command ring that sub_8222AC38 allocates in (r31 there): base +4, capacity +8, the render
// thread's read +12, its limit +16, its done position +24, the producer's write +32, its space limit +36, its
// committed write +40, wrap mark +52, published to the render thread +60, the render thread's published done +64.
bool IsRingWait(uint32_t lr) { return (lr | 0x80000000u) == 0x8222AD2C || (lr | 0x80000000u) == 0x8222ACAC; }

std::string RingText(const uint8_t* base, uint32_t ring) {
  if (ring < 0x40000000u || ring >= 0xFFFF0000u) return "ring not read";
  char text[200];
  std::snprintf(text, sizeof(text),
                "ring %08X: capacity %u, read %d, limit %d, done %d, write %d, space %d, committed %d, wrap %d, "
                "published %d, done published %d",
                ring, LoadU32(base, ring + 8), int32_t(LoadU32(base, ring + 12)), int32_t(LoadU32(base, ring + 16)),
                int32_t(LoadU32(base, ring + 24)), int32_t(LoadU32(base, ring + 32)),
                int32_t(LoadU32(base, ring + 36)), int32_t(LoadU32(base, ring + 40)),
                int32_t(LoadU32(base, ring + 52)), int32_t(LoadU32(base, ring + 60)),
                int32_t(LoadU32(base, ring + 64)));
  return text;
}

std::string YieldSitesText(double seconds);
std::atomic<int64_t> g_sites_since{0};

// Every 5 s from any thread that yields, so the sites are logged when the game loop does not tick too.
void LogYieldSites() {
  const int64_t now = Clock::now().time_since_epoch().count();
  int64_t since = g_sites_since.load(std::memory_order_relaxed);
  if (since == 0) {
    g_sites_since.compare_exchange_strong(since, now);
    return;
  }
  const double seconds = std::chrono::duration<double>(Clock::duration(now - since)).count();
  if (seconds < 5.0 || !g_sites_since.compare_exchange_strong(since, now)) return;
  REXLOG_INFO("Fable II: yields other than the tick wait's (sub_82CBD098, and sub_82CC2028 SleepEx with 0 ms), a "
              "second by return address (and the one above it): {}", YieldSitesText(seconds));
}

uint32_t GuestThreadId(const PPCContext& ctx, const uint8_t* base) {
  return LoadU32(base, LoadU32(base, ctx.r13.u32 + 256) + 332);
}

void OtherYield(PPCContext& ctx, uint8_t* base, bool sleep, void (*call)(PPCContext&, uint8_t*)) {
  const uint64_t key = YieldKey(ctx, base, sleep);
  const int site = YieldSiteOf(key);
  YieldRun& run = t_yield_run;
  const auto start = Clock::now();
  if (run.site != site || start - run.last > std::chrono::milliseconds(1)) {
    run.site = site;
    run.start = start;
    run.owner = LoadU32(base, kDeviceOwner);
    run.owner_next = LoadU32(base, kDeviceOwnerNext);
    run.section.clear();
    run.ring = IsRingWait(uint32_t(key >> 32) & 0x7FFFFFFFu) ? RingText(base, ctx.r31.u32) : std::string();
    run.logged = false;
  } else if (run.section.empty() && start - run.start > std::chrono::milliseconds(1)) {
    run.section = SectionText(base);
  }
  const uint32_t thread = GuestThreadId(ctx, base);
  const uint32_t ring = ctx.r31.u32;
  call(ctx, base);
  LogYieldSites();
  const auto end = Clock::now();
  run.last = end;
  if (site < 0) {
    g_yield_other.fetch_add(1, std::memory_order_relaxed);
    return;
  }
  YieldSite& s = g_yield_sites[site];
  s.calls.fetch_add(1, std::memory_order_relaxed);
  s.ns.fetch_add(uint64_t(std::chrono::nanoseconds(end - start).count()), std::memory_order_relaxed);
  const uint64_t length = uint64_t(std::chrono::nanoseconds(end - run.start).count());
  uint64_t longest = s.longest_ns.load(std::memory_order_relaxed);
  while (length > longest && !s.longest_ns.compare_exchange_weak(longest, length)) {
  }
  if (!run.logged && end - run.start > std::chrono::milliseconds(50) &&
      g_long_waits_logged.fetch_add(1, std::memory_order_relaxed) < 60) {
    run.logged = true;
    REXLOG_INFO("Fable II: a yield wait of thread {:08X} at {} {:08X} (above {:08X}) past 50 ms; at its start "
                "83360188 = {:08X}, 8336018C = {:08X}; now {:08X}, {:08X}; after 1 ms: {}; now: {}{}{}{}",
                thread, sleep ? "SleepEx(0)" : "82CBD098", uint32_t(key >> 32) & 0x7FFFFFFFu, uint32_t(key),
                run.owner, run.owner_next, LoadU32(base, kDeviceOwner), LoadU32(base, kDeviceOwnerNext),
                run.section.empty() ? std::string("not read") : run.section, SectionText(base),
                run.ring.empty() ? "" : "; at its start: ", run.ring,
                run.ring.empty() ? std::string() : "; now: " + RingText(base, ring));
  }
}

std::string YieldSitesText(double seconds) {
  std::string text;
  char item[160];
  for (YieldSite& site : g_yield_sites) {
    const uint64_t lr = site.lr.load(std::memory_order_relaxed);
    const uint64_t calls = site.calls.exchange(0, std::memory_order_relaxed);
    const uint64_t ns = site.ns.exchange(0, std::memory_order_relaxed);
    const uint64_t longest = site.longest_ns.exchange(0, std::memory_order_relaxed);
    if (lr == 0 || calls == 0) continue;
    std::snprintf(item, sizeof(item), "%s%s %08X (%08X) %.0f a second, %.1f ms a second in them, longest wait %.1f ms",
                  text.empty() ? "" : "; ", (lr >> 63) ? "SleepEx(0)" : "82CBD098",
                  uint32_t(lr >> 32) & 0x7FFFFFFFu, uint32_t(lr), double(calls) / seconds, ns / 1e6 / seconds,
                  longest / 1e6);
    text += item;
  }
  const uint64_t other = g_yield_other.exchange(0, std::memory_order_relaxed);
  if (other) {
    std::snprintf(item, sizeof(item), "%sothers %.0f a second", text.empty() ? "" : "; ", double(other) / seconds);
    text += item;
  }
  return text.empty() ? std::string("none") : text;
}

void CountLoopClock(const PPCContext& ctx, double left) {
  LoopClock& c = g_loop_clock;
  const auto now = Clock::now();
  const uint64_t reads = fable2::GameClockReads();
  if (c.has) {
    const double loop = ctx.f31.f64 - c.loop, host = std::chrono::duration<double>(now - c.host).count();
    ++c.waits;
    if (loop == 0.0) {
      ++c.unchanged;
    } else {
      ++c.moved;
      c.loop_most = std::max(c.loop_most, loop);
    }
    c.loop_sum += loop;
    c.host_sum += host;
    c.host_most = std::max(c.host_most, host);
    c.read_sum += reads - c.reads;
    if (!(left > 0.0)) {
      ++c.left_due;
    } else if (left > 1.0) {
      ++c.left_far;
    } else if (std::chrono::nanoseconds(int64_t(left * 1e9)) - kTickMargin < kTickMinSleep) {
      ++c.left_short;
    }
  }
  c.has = true;
  c.loop = ctx.f31.f64;
  c.host = now;
  c.reads = reads;
}

std::string LoopClockText() {
  LoopClock& c = g_loop_clock;
  if (!c.waits) return "no waits";
  char text[512];
  std::snprintf(text, sizeof(text),
                "loop time unchanged at %llu waits, moved at %llu (%.3f ms a move on average, %.3f ms the most), "
                "%.3f s of it a second of host time; host time between two waits %.1f us on average, %.3f ms the "
                "most; the game's clock read %.2f times a wait; time left at the wait: due %llu, too short to sleep "
                "%llu, over 1 s %llu",
                static_cast<unsigned long long>(c.unchanged), static_cast<unsigned long long>(c.moved),
                c.moved ? c.loop_sum * 1e3 / double(c.moved) : 0.0, c.loop_most * 1e3,
                c.host_sum > 0 ? c.loop_sum / c.host_sum : 0.0, c.host_sum * 1e6 / double(c.waits),
                c.host_most * 1e3, double(c.read_sum) / double(c.waits), static_cast<unsigned long long>(c.left_due),
                static_cast<unsigned long long>(c.left_short), static_cast<unsigned long long>(c.left_far));
  const bool has = c.has;
  const double loop = c.loop;
  const auto host = c.host;
  const uint64_t reads = c.reads;
  c = LoopClock{};
  c.has = has;
  c.loop = loop;
  c.host = host;
  c.reads = reads;
  return text;
}

double TickDue(const PPCContext& ctx) {
  return ctx.f26.f64 + (double(int32_t(ctx.r28.u32)) + 1.0 - double(int32_t(ctx.r23.u32))) / ctx.f25.f64;
}

void CountTicks(uint32_t last_tick) {
  g_tick_waits.fetch_add(1, std::memory_order_relaxed);
  if (g_has_last_tick && last_tick != g_last_tick) {
    const uint32_t ran = last_tick - g_last_tick;
    (ran == 1 ? g_ticks_one : g_ticks_late).fetch_add(1, std::memory_order_relaxed);
    if (ran > g_ticks_most.load(std::memory_order_relaxed)) g_ticks_most.store(ran, std::memory_order_relaxed);
    const int64_t late = std::chrono::nanoseconds(g_last_return - g_last_due).count();
    if (ran == 1 && late >= 0) {
      ++g_late_count;
      g_late_ns += uint64_t(late);
      g_late_most_ns = std::max<uint64_t>(g_late_most_ns, uint64_t(late));
      if (late > 1000000) ++g_late_over_ms;
      if (late > 20000000 && g_late_logged < 40) {
        ++g_late_logged;
        REXLOG_INFO("Fable II: tick {} started {:.1f} ms after its time; its last wait was called {:.1f} ms before "
                    "the time and returned after {:.1f} ms ({})",
                    last_tick, late / 1e6, std::chrono::duration<double, std::milli>(g_last_due - g_last_call).count(),
                    std::chrono::duration<double, std::milli>(g_last_return - g_last_call).count(),
                    g_last_sleep_ns < 0 ? std::string("yielded")
                                        : "slept, asked " + std::to_string(g_last_sleep_ns / 1000) + " us");
        if (REXCVAR_GET(fable2_late_tick_threads)) {
          std::lock_guard<std::mutex> lock(g_wake_mutex);
          REXLOG_INFO("Fable II: tick {} threads: just after the late wake: {}; at the next wait: {}", last_tick,
                      g_wake_snapshot.empty() ? std::string("no late wake, or not read yet") : g_wake_snapshot,
                      fable2::ThreadSnapshot());
        }
      }
    }
    std::lock_guard<std::mutex> lock(g_wake_mutex);
    g_wake_snapshot.clear();
  }
  g_last_tick = last_tick;
  g_has_last_tick = true;
  const int64_t now = Clock::now().time_since_epoch().count();
  int64_t since = g_tick_since.load(std::memory_order_relaxed);
  if (since == 0) {
    g_tick_since.compare_exchange_strong(since, now);
    return;
  }
  const double seconds = std::chrono::duration<double>(Clock::duration(now - since)).count();
  if (seconds < 5.0 || !g_tick_since.compare_exchange_strong(since, now)) return;
  REXLOG_INFO("Fable II: game loop {:.0f} waits a second, {:.0f} slept ({:.1f} ms a second); ticks between two "
              "waits: one {}, more {} (most {}); a tick's start after its time: {:.3f} ms on average, {:.3f} ms "
              "the most, {} over 1 ms; sleeps over their time: {} under 1 ms, {} 1-5 ms, {} 5-20 ms, {} over 20 ms",
              g_tick_waits.exchange(0) / seconds, g_tick_sleeps.exchange(0) / seconds,
              g_tick_slept_ns.exchange(0) / 1e6 / seconds, g_ticks_one.exchange(0), g_ticks_late.exchange(0),
              g_ticks_most.exchange(0), g_late_count ? g_late_ns / 1e6 / double(g_late_count) : 0.0,
              g_late_most_ns / 1e6, g_late_over_ms, g_sleep_over[0].exchange(0), g_sleep_over[1].exchange(0),
              g_sleep_over[2].exchange(0), g_sleep_over[3].exchange(0));
  REXLOG_INFO("Fable II: game loop clock between two waits: {}", LoopClockText());
  g_late_count = g_late_ns = g_late_most_ns = g_late_over_ms = 0;
}

// True: slept until kTickMargin before the next tick.
bool SleepToTick(const PPCContext& ctx) {
  const double left = TickDue(ctx) - ctx.f31.f64;
  if (!(left > 0.0) || left > 1.0) return false;
  const auto sleep = std::chrono::nanoseconds(int64_t(left * 1e9)) - kTickMargin;
  if (sleep < kTickMinSleep) return false;
  const bool threads = REXCVAR_GET(fable2_late_tick_threads);
  const uint64_t faults = threads ? fable2::ProcessPageFaults() : 0;
  const auto start = Clock::now();
  if (!any360::sys::PreciseSleep(sleep)) return false;
  const auto over = Clock::now() - start - sleep;
  g_sleep_over[over < std::chrono::milliseconds(1)    ? 0
               : over < std::chrono::milliseconds(5)  ? 1
               : over < std::chrono::milliseconds(20) ? 2
                                                      : 3]
      .fetch_add(1, std::memory_order_relaxed);
  g_last_sleep_ns = std::chrono::nanoseconds(sleep).count();
  if (threads && g_late_logged < 40 && over > std::chrono::milliseconds(5)) {
    const uint64_t faulted = fable2::ProcessPageFaults() - faults;
    std::thread([faulted] {
      char memory[96];
      std::snprintf(memory, sizeof(memory), "; %llu page faults in the sleep, %.1f GB free",
                    static_cast<unsigned long long>(faulted), fable2::FreeMemoryGB());
      std::string text = fable2::ThreadSnapshot() + memory;
      std::lock_guard<std::mutex> lock(g_wake_mutex);
      g_wake_snapshot = std::move(text);
    }).detach();
  }
  g_tick_sleeps.fetch_add(1, std::memory_order_relaxed);
  g_tick_slept_ns.fetch_add(uint64_t(std::chrono::nanoseconds(Clock::now() - start).count()),
                            std::memory_order_relaxed);
  return true;
}

}  // namespace

extern "C" void sub_82CBD098(PPCContext& __restrict ctx, uint8_t* base) {
  if (ctx.lr != 0x8227720C) {
    if (REXCVAR_GET(fable2_wait_stats)) {
      OtherYield(ctx, base, false, __imp__sub_82CBD098);
    } else {
      __imp__sub_82CBD098(ctx, base);
    }
    return;
  }
  const bool count = REXCVAR_GET(fable2_tick_wait) || REXCVAR_GET(fable2_wait_stats);
  if (count) {
    CountTicks(ctx.r28.u32);
    const double left = TickDue(ctx) - ctx.f31.f64;
    CountLoopClock(ctx, left);
    g_last_call = Clock::now();
    g_last_due = g_last_call + std::chrono::nanoseconds(int64_t(std::clamp(left, -1.0, 1.0) * 1e9));
    g_last_sleep_ns = -1;
  }
  if (REXCVAR_GET(fable2_tick_wait)) {
    if (SleepToTick(ctx)) {
      ctx.r3.u64 = 1;
    } else if (REXCVAR_GET(fable2_tick_host_yield)) {
      std::this_thread::yield();
      ctx.r3.u64 = 1;
    } else {
      __imp__sub_82CBD098(ctx, base);
    }
  } else if (const int us = REXCVAR_GET(fable2_tick_sleep_us); us > 0) {
    SleepMicroseconds(us);
    ctx.r3.u64 = 1;
  } else {
    __imp__sub_82CBD098(ctx, base);
  }
  if (count) g_last_return = Clock::now();
}

namespace {

std::atomic<uint64_t> g_frames_new{0}, g_frames_again{0};
uint32_t g_last_ring = 0, g_last_slot = 0;
bool g_has_slot = false;
std::atomic<int64_t> g_frames_since{0};

void CountFrame(uint32_t ring, uint32_t slot) {
  const bool again = g_has_slot && ring == g_last_ring && slot == g_last_slot;
  (again ? g_frames_again : g_frames_new).fetch_add(1, std::memory_order_relaxed);
  g_last_ring = ring, g_last_slot = slot, g_has_slot = true;
  const int64_t now = Clock::now().time_since_epoch().count();
  int64_t since = g_frames_since.load(std::memory_order_relaxed);
  if (since == 0) {
    g_frames_since.compare_exchange_strong(since, now);
    return;
  }
  const double seconds = std::chrono::duration<double>(Clock::duration(now - since)).count();
  if (seconds < 5.0 || !g_frames_since.compare_exchange_strong(since, now)) return;
  const uint64_t fresh = g_frames_new.exchange(0), repeated = g_frames_again.exchange(0);
  REXLOG_INFO("Fable II: frames drawn {:.1f} a second on a new frame of the game loop, {:.1f} again on the same one",
              fresh / seconds, repeated / seconds);
}

}  // namespace

extern "C" void sub_822943E8(PPCContext& __restrict ctx, uint8_t* base) {
  const bool count = ctx.lr == 0x822E065C && REXCVAR_GET(fable2_frame_stats);
  const uint32_t ring = ctx.r3.u32;
  __imp__sub_822943E8(ctx, base);
  if (count) CountFrame(ring, LoadU32(base, ring + 64));
}

namespace fable2 {
double GameClockOwn();
double GameClockGiven();
}
double TimeBaseSeconds(const uint8_t* base);

namespace {

double LoadF64(const uint8_t* base, uint32_t address) {
  uint64_t bits;
  std::memcpy(&bits, base + address, 8);
  bits = __builtin_bswap64(bits);
  double value;
  std::memcpy(&value, &bits, 8);
  return value;
}

// The times of the last update the render thread has read, per ring (sub_822E0508 keeps them at 8335F610 + 8 x its
// r4, and reads updates until that time reaches the time it is asked to draw for); the title's time base origin and
// rate (8349 6EC0 / 6EC8), which the game thread and the render thread subtract and divide by.
std::string RenderTimesText(const uint8_t* base, double asked) {
  char text[400];
  std::snprintf(text, sizeof(text),
                "asked %.3f s; the game's clock: its own %.3f s, given %.3f s, time base %.3f s (asked - time base "
                "%.3f s, the updates being stamped from it); last update read per ring: %.3f, %.3f, %.3f, %.3f s; time "
                "base origin %.0f, rate %.0f",
                asked, fable2::GameClockOwn(), fable2::GameClockGiven(), TimeBaseSeconds(base),
                asked - TimeBaseSeconds(base), LoadF64(base, 0x8335F610),
                LoadF64(base, 0x8335F618), LoadF64(base, 0x8335F620), LoadF64(base, 0x8335F628),
                LoadF64(base, 0x83496EC0), LoadF64(base, 0x83496EC8));
  return text;
}

double g_last_render_time = 0.0, g_render_advance = 0.0, g_render_step_min = 1e9, g_render_step_max = 0.0;
uint64_t g_render_frames = 0, g_render_back = 0, g_render_one_tick = 0;
bool g_has_render_time = false;
Clock::time_point g_render_since{};

void CountRenderTime(const uint8_t* base, double time) {
  const auto now = Clock::now();
  if (g_has_render_time) {
    const double step = time - g_last_render_time;
    g_render_advance += step;
    g_render_step_min = std::min(g_render_step_min, step);
    g_render_step_max = std::max(g_render_step_max, step);
    ++g_render_frames;
    g_render_back += step < 0.0;
    g_render_one_tick += std::abs(step - 1.0 / 30.0) < 1e-5;
  } else {
    g_render_since = now;
  }
  g_last_render_time = time;
  g_has_render_time = true;
  const double seconds = std::chrono::duration<double>(now - g_render_since).count();
  if (seconds < 5.0) return;
  REXLOG_INFO("Fable II: render time {:.3f} s a second over {:.1f} frames a second; a frame's step {:.2f} to {:.2f} ms; "
              "{} frames drawn for an earlier time than the frame before, {} one tick (33.33 ms) after it",
              g_render_advance / seconds, g_render_frames / seconds, g_render_step_min * 1e3, g_render_step_max * 1e3,
              g_render_back, g_render_one_tick);
  REXLOG_INFO("Fable II: render times: {}", RenderTimesText(base, time));
  g_render_back = g_render_one_tick = 0;
  g_render_advance = 0.0;
  g_render_step_min = 1e9;
  g_render_step_max = 0.0;
  g_render_frames = 0;
  g_render_since = now;
}

}  // namespace

// The draws of a frame (sub_8236C520 calls it once a frame drawn with f1, the time the frame is drawn for: the time
// base's count over its frequency, less a delay).
extern "C" void sub_821C38C8(PPCContext& __restrict ctx, uint8_t* base) {
  if (REXCVAR_GET(fable2_render_time_stats)) CountRenderTime(base, ctx.f1.f64);
  __imp__sub_821C38C8(ctx, base);
}

extern "C" void sub_82CC2028(PPCContext& __restrict ctx, uint8_t* base) {
  if (ctx.r3.u32 == 0 && REXCVAR_GET(fable2_wait_stats)) {
    OtherYield(ctx, base, true, __imp__sub_82CC2028);
  } else {
    __imp__sub_82CC2028(ctx, base);
  }
}
