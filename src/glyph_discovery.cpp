// Finding Fable II's pad prompt textures, behind --fable2_glyph_discovery (off).
//
// The GUI draws a texture by id: sub_822CA580 hashes its path (FNV-1, 32 bits, over the low byte of each UTF-16
// character), and the prompts are art\gui\controller\icon_button_a/b/x/y and art\gui\controller\24x24\*. With the
// switch on, each hash of a path under art\gui\controller is logged with its id, and every D3D texture the game creates
// (sub_82B923B8, D3DDevice_CreateTexture) is logged with its size, format, fetch constant base and the two return
// addresses above it, so the textures holding the prompts and the code that makes them can be read from one launch.
#include <rex/cvar.h>
#include <rex/logging.h>

#include <atomic>
#include <bit>
#include <cstring>
#include <string>

#include "any360/host/rexglue.h"

REXCVAR_DEFINE_BOOL(fable2_glyph_discovery, false, "Fable II",
                    "Log the controller texture paths' ids and the D3D textures the game creates");

extern "C" void __imp__sub_822CA580(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_82B923B8(PPCContext& __restrict ctx, uint8_t* base);

namespace {

uint32_t U32(const uint8_t* base, uint32_t address) {
  uint32_t v;
  std::memcpy(&v, base + address, 4);
  return std::byteswap(v);
}

std::string WidePath(const uint8_t* base, uint32_t address) {
  std::string s;
  for (uint32_t i = 0; i < 260; ++i) {
    uint16_t c;
    std::memcpy(&c, base + address + i * 2, 2);
    c = std::byteswap(c);
    if (!c) break;
    s.push_back(c < 0x80 ? char(c) : '?');
  }
  return s;
}

bool HasController(const std::string& path) {
  std::string lower;
  for (char c : path) lower.push_back(char(c >= 'A' && c <= 'Z' ? c + 32 : c));
  return lower.find("controller") != std::string::npos;
}

std::atomic<uint32_t> g_textures{0};

}  // namespace

extern "C" void sub_822CA580(PPCContext& __restrict ctx, uint8_t* base) {
  if (!REXCVAR_GET(fable2_glyph_discovery) || !ctx.r3.u32) {
    __imp__sub_822CA580(ctx, base);
    return;
  }
  const std::string path = WidePath(base, ctx.r3.u32);
  __imp__sub_822CA580(ctx, base);
  if (HasController(path)) {
    REXLOG_INFO("Fable II glyphs: path {} id {:08X}", path, ctx.r3.u32);
  }
}

extern "C" void sub_82B923B8(PPCContext& __restrict ctx, uint8_t* base) {
  if (!REXCVAR_GET(fable2_glyph_discovery)) {
    __imp__sub_82B923B8(ctx, base);
    return;
  }
  const uint32_t width = ctx.r3.u32, height = ctx.r4.u32, levels = ctx.r5.u32, usage = ctx.r7.u32,
                 format = ctx.r8.u32;
  const uint32_t lr = uint32_t(ctx.lr);
  const uint32_t frame = U32(base, ctx.r1.u32);
  const uint32_t lr2 = frame ? U32(base, frame - 8) : 0;
  __imp__sub_82B923B8(ctx, base);
  const uint32_t texture = ctx.r3.u32;
  const uint32_t fetch_base = texture ? U32(base, texture + 32) & 0xFFFFF000u : 0;
  if (g_textures.fetch_add(1, std::memory_order_relaxed) < 4000) {
    REXLOG_INFO("Fable II glyphs: texture {}x{} levels {} usage {:08X} format {:08X} -> {:08X} base {:08X} from "
                "{:08X} {:08X}",
                width, height, levels, usage, format, texture, fetch_base, lr, lr2);
  }
}
