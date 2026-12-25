// The game's search of an object's 8-byte entries by id (sub_82284448), in native code.
//
// r3 an object: +28 a 16-bit word whose bit 0 picks its entries (+68 when set, else +32), +31 their count (a byte).
// r4 the id. Each entry's first word holds the id in its top 27 bits. Returns the first entry with the id, else 0;
// r5-r11 are left as the game's code leaves them.
// --fable2_id_search (on by default; its verify: 0 different over 22.8M calls) runs it natively;
// --fable2_id_search_verify runs both and compares r3 and r5-r11, logging the counts every 5 s.
#include <rex/cvar.h>
#include <rex/logging.h>

#include <atomic>
#include <chrono>
#include <cstring>

#include "any360/host/rexglue.h"
#include "any360/host/xdk_natives.h"

REXCVAR_DEFINE_BOOL(fable2_id_search, true, "Fable II", "The search of an object's entries by id in native code");
REXCVAR_DEFINE_BOOL(fable2_id_search_verify, false, "Fable II",
                    "Run the search of an object's entries by id both ways and compare the results");

extern "C" void __imp__sub_82284448(PPCContext& __restrict ctx, uint8_t* base);

namespace {

using Clock = std::chrono::steady_clock;

std::atomic<uint64_t> g_calls{0}, g_left{0}, g_verified{0}, g_different{0};
std::atomic<int64_t> g_since{0};

void LogCounts() {
  const int64_t now = Clock::now().time_since_epoch().count();
  int64_t since = g_since.load(std::memory_order_relaxed);
  if (since == 0) {
    g_since.compare_exchange_strong(since, now);
    return;
  }
  if (std::chrono::duration<double>(Clock::duration(now - since)).count() < 5.0 ||
      !g_since.compare_exchange_strong(since, now))
    return;
  REXLOG_INFO("Fable II: id search {} calls, {} left to the game's code, {} verified, {} different",
              g_calls.exchange(0), g_left.exchange(0), g_verified.exchange(0), g_different.exchange(0));
}

// False (nothing done) while the runtime's memory mapping is not resolved or the object is not plain memory.
bool Search(PPCContext& ctx, uint8_t* base) {
  namespace xdk = any360::host::rexglue::xdk;
  if (xdk::g_mode == xdk::Mode::kUnresolved) return false;
  const any360::xdk::Memory mem{base, xdk::g_memory.physical_offset};
  const uint32_t object = ctx.r3.u32, id = ctx.r4.u32;
  if (!any360::xdk::IsPlainMemory(object, 68)) return false;
  uint16_t flags;
  std::memcpy(&flags, mem.Host(object + 28), 2);
  flags = __builtin_bswap16(flags);
  const uint64_t entries64 = uint64_t(ctx.r3.s64 + ((flags & 1) ? 68 : 32));
  const uint32_t entries = uint32_t(entries64);
  const uint32_t count = *mem.Host(object + 31);
  if (count && !any360::xdk::IsPlainMemory(entries, count * 8)) return false;
  ctx.r8.u64 = entries64;
  ctx.r9.u64 = count;
  ctx.r10.u64 = 0;
  ctx.r11.u64 = flags;
  ctx.r3.u64 = 0;
  for (uint32_t i = 0; i < count; ++i) {
    uint32_t word;
    std::memcpy(&word, mem.Host(entries + i * 8), 4);
    word = __builtin_bswap32(word);
    ctx.r7.u64 = i * 8;
    ctx.r6.u64 = word;
    ctx.r5.u64 = word >> 5;
    if ((word >> 5) == id) {
      ctx.r11.u64 = (i * 8) & 0x7F8;
      ctx.r3.u64 = ctx.r11.u64 + entries64;
      return true;
    }
    ctx.r10.u64 = (i + 1) & 0xFF;
    ctx.r11.u64 = ctx.r10.u64;
  }
  return true;
}

}  // namespace

extern "C" void sub_82284448(PPCContext& __restrict ctx, uint8_t* base) {
  const bool verify = REXCVAR_GET(fable2_id_search_verify);
  if (!REXCVAR_GET(fable2_id_search) && !verify) {
    __imp__sub_82284448(ctx, base);
    return;
  }
  g_calls.fetch_add(1, std::memory_order_relaxed);
  if (!verify) {
    if (!Search(ctx, base)) {
      g_left.fetch_add(1, std::memory_order_relaxed);
      __imp__sub_82284448(ctx, base);
    }
    return;
  }
  const uint32_t object = ctx.r3.u32;
  PPCContext native = ctx;
  const bool done = Search(native, base);
  __imp__sub_82284448(ctx, base);
  if (!done) {
    g_left.fetch_add(1, std::memory_order_relaxed);
  } else {
    g_verified.fetch_add(1, std::memory_order_relaxed);
    if (native.r3.u64 != ctx.r3.u64 || native.r5.u64 != ctx.r5.u64 || native.r6.u64 != ctx.r6.u64 ||
        native.r7.u64 != ctx.r7.u64 || native.r8.u64 != ctx.r8.u64 || native.r9.u64 != ctx.r9.u64 ||
        native.r10.u64 != ctx.r10.u64 || native.r11.u64 != ctx.r11.u64) {
      if (g_different.fetch_add(1, std::memory_order_relaxed) < 8)
        REXLOG_WARN("Fable II: id search differs (object {:08x}, id {:x}: native {:x}, the game's {:x})",
                    object, ctx.r4.u32, native.r3.u64, ctx.r3.u64);
    }
  }
  LogCounts();
}
// Recorded as a binding, so the verify report names it and coverage counts it.
ANY360_XDK_BOUND(82284448, Fable2IdSearch)
