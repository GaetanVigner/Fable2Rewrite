// The display swap interval.
//
// sub_82B9C7F8 (the D3D runtime's swap, inlined in the game) reads the device's presentation interval at +13596
// (0 or 1: one vblank, 2: two, 4: three, 0x80000000: immediate) and packs it into the GPU callback that queues the
// front buffer (sub_82B9C648): the vblank handler (sub_82B9C530) shows it once the vblank count reaches the last
// swap's plus that interval. The game sets two vblanks, so at 60 Hz it shows 30 frames a second.
// --fable2_present_interval: 0 keeps the game's own, 1 to 3 swaps every N vblanks. The game's value is logged
// when it changes.
#include <rex/cvar.h>
#include <rex/logging.h>

#include <atomic>
#include <cstring>

#include "any360/host/rexglue.h"

REXCVAR_DEFINE_INT32(fable2_present_interval, 0, "Fable II",
                     "Vblanks between two swaps: 0 the game's own (2), 1 to 3 that many");

extern "C" void __imp__sub_82B9C7F8(PPCContext& __restrict ctx, uint8_t* base);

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
