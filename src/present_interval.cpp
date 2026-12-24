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
#include <rex/cvar.h>
#include <rex/logging.h>

#include <atomic>
#include <cstring>
#include <string>

#include "any360/host/rexglue.h"

REXCVAR_DEFINE_INT32(fable2_present_interval, 0, "Fable II",
                     "Vblanks between two swaps: 0 the game's own (2), 1 to 3 that many");
REXCVAR_DEFINE_INT32(fable2_game_interval, 0, "Fable II",
                     "The game's own presentation interval, set before its device is made: 0 its choice (2), 1 to 3");

extern "C" void __imp__sub_82B9C7F8(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_82B69978(PPCContext& __restrict ctx, uint8_t* base);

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
  __imp__sub_82B69978(ctx, base);
}
