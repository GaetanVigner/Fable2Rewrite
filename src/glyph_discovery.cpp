// Finding Fable II's pad prompt textures, behind --fable2_glyph_discovery (off).
//
// The GUI draws a texture by id: sub_822CA580 hashes its path (FNV-1, 32 bits, over the low byte of each UTF-16
// character), and the prompts are art\gui\controller\icon_button_a/b/x/y and art\gui\controller\24x24\*. With the
// switch on, each hash of a path under art\gui\controller is logged with its id, and every D3D texture the game creates
// (sub_82B923B8, D3DDevice_CreateTexture) is logged with its size, format, fetch constant base and the two return
// addresses above it, so the textures holding the prompts and the code that makes them can be read from one launch.
// Every texture header given its memory (sub_8225FDB0, the XGraphics base offset: r3 the texture, r4 the base, r5
// the mip base) is logged too, with its size and three return addresses: the streamed textures, which CreateTexture
// never sees.
// The resource cache (the object at *(0x833357D8)) is logged once with its vtable, and each get by id (sub_82C64708,
// r3 the id, r4 where the handle goes) for a controller id logs the handle and its first words.
// The cache's get (vtable +16, sub_82C65D80: r3 the handle out, r4 the cache, r5 the path) and its load on a miss
// (sub_82B40BD0, same arguments) log the handle for a controller path: id from the path string (+28 after the hash).
// The cache's get by entry (vtable +0x70, sub_82C66CC8, same arguments and r6 a flag: finds the path's id in the
// list at +64, then sub_82C66570 makes the handle) is logged the same way: the GUI reaches its icons through it.
// A thread also looks, every 15 s, for the ids of the controller textures in guest memory and logs the 128 bytes
// around each place one is found (the texture objects that hold them).
#include <rex/cvar.h>
#include <rex/logging.h>

#include <atomic>
#include <chrono>
#include <thread>
#include <utility>
#include <vector>
#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstring>
#include <string>

#include "any360/host/rexglue.h"

#ifdef _WIN32
#include <windows.h>
#endif

REXCVAR_DEFINE_BOOL(fable2_glyph_discovery, false, "Fable II",
                    "Log the controller texture paths' ids and the D3D textures the game creates");

extern "C" void __imp__sub_822CA580(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_82B923B8(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_8225FDB0(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_82C64708(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_82C65D80(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_82B40BD0(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void __imp__sub_82C66CC8(PPCContext& __restrict ctx, uint8_t* base);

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
std::atomic<uint64_t> g_gets{0}, g_loads{0}, g_entries{0};

constexpr uint32_t PathId(const char* path) {
  uint32_t h = 0x811C9DC5u;
  for (; *path; ++path) h = (h * 0x01000193u) ^ uint8_t(*path);
  return h;
}
static_assert(PathId("art\\gui\\controller\\icon_button_a.tex") == 0x448CC960u);

constexpr const char* kPaths[] = {
    "art\\gui\\controller\\icon_button_a", "art\\gui\\controller\\icon_button_b",
    "art\\gui\\controller\\icon_button_x", "art\\gui\\controller\\icon_button_y",
    "art\\gui\\controller\\24x24\\start", "art\\gui\\controller\\24x24\\back",
    "art\\gui\\controller\\24x24\\dpad", "art\\gui\\controller\\24x24\\leftbutton",
    "art\\gui\\controller\\24x24\\rightbutton", "art\\gui\\controller\\24x24\\lefttrigger",
    "art\\gui\\controller\\24x24\\righttrigger", "art\\gui\\controller\\24x24\\left",
    "art\\gui\\controller\\24x24\\right",
};

bool IsControllerId(uint32_t v) {
  for (const char* p : kPaths) {
    if (v == PathId((std::string(p) + ".tex").c_str())) return true;
  }
  return false;
}

std::string Words(const uint8_t* base, uint32_t at, int count) {
  std::string out;
  for (int i = 0; i < count; ++i) {
    char buf[12];
    std::snprintf(buf, sizeof(buf), "%08X ", U32(base, at + 4u * uint32_t(i)));
    out += buf;
  }
  return out;
}

void LogCache(const uint8_t* base) {
  const uint32_t cache = U32(base, 0x833357D8u);
  if (!cache) return;
  const uint32_t vtable = U32(base, cache);
  REXLOG_INFO("Fable II glyphs: cache {:08X} vtable {:08X}: {}; object: {}", cache, vtable, Words(base, vtable, 24),
              Words(base, cache, 32));
}

void Scan(const uint8_t* base) {
  LogCache(base);
  REXLOG_INFO("Fable II glyphs: cache calls so far: get {}, load {}, entry {}", g_gets.load(), g_loads.load(),
              g_entries.load());
  std::vector<std::pair<uint32_t, std::string>> ids;
  for (const char* p : kPaths) {
    ids.push_back({PathId(p), p});
    ids.push_back({PathId((std::string(p) + ".tex").c_str()), std::string(p) + ".tex"});
  }
  uint32_t logged = 0;
#ifdef _WIN32
  for (uint64_t a = 0x40000000ull; a < 0x100000000ull && logged < 200;) {
    MEMORY_BASIC_INFORMATION info;
    if (!VirtualQuery(base + a, &info, sizeof(info))) break;
    const uint64_t begin = uint64_t(reinterpret_cast<const uint8_t*>(info.BaseAddress) - base);
    const uint64_t end = std::min<uint64_t>(begin + info.RegionSize, 0x100000000ull);
    if (info.State == MEM_COMMIT && !(info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) && info.Protect) {
      for (uint64_t at = std::max<uint64_t>(begin, 0x40000000ull); at + 4 <= end && logged < 200; at += 4) {
        const uint32_t v = U32(base, uint32_t(at));
        for (const auto& [id, path] : ids) {
          if (v != id) continue;
          std::string words;
          const uint64_t from = std::max<uint64_t>(at >= 64 ? at - 64 : 0, begin);
          for (uint64_t w = from; w < std::min<uint64_t>(at + 64, end); w += 4) {
            char buf[12];
            std::snprintf(buf, sizeof(buf), "%08X ", U32(base, uint32_t(w)));
            words += buf;
          }
          REXLOG_INFO("Fable II glyphs: id {:08X} ({}) at {:08X}; words from {:08X}: {}", id, path, uint32_t(at),
                      uint32_t(from), words);
          ++logged;
        }
      }
    }
    a = end > a ? end : a + 0x1000;
  }
#endif
  REXLOG_INFO("Fable II glyphs: memory scan done, {} places", logged);
}

void StartScanner(const uint8_t* base) {
  static std::atomic<bool> started{false};
  if (started.exchange(true)) return;
  std::thread([base] {
    for (int i = 0; i < 20; ++i) {
      std::this_thread::sleep_for(std::chrono::seconds(15));
      Scan(base);
    }
  }).detach();
}

}  // namespace

extern "C" void sub_822CA580(PPCContext& __restrict ctx, uint8_t* base) {
  if (!REXCVAR_GET(fable2_glyph_discovery) || !ctx.r3.u32) {
    __imp__sub_822CA580(ctx, base);
    return;
  }
  StartScanner(base);
  const std::string path = WidePath(base, ctx.r3.u32);
  const uint32_t lr = uint32_t(ctx.lr);
  const uint32_t frame = U32(base, ctx.r1.u32);
  const uint32_t lr2 = frame ? U32(base, frame - 8) : 0;
  const uint32_t frame2 = frame ? U32(base, frame) : 0;
  const uint32_t lr3 = frame2 ? U32(base, frame2 - 8) : 0;
  const uint32_t frame3 = frame2 ? U32(base, frame2) : 0;
  const uint32_t lr4 = frame3 ? U32(base, frame3 - 8) : 0;
  __imp__sub_822CA580(ctx, base);
  if (HasController(path)) {
    REXLOG_INFO("Fable II glyphs: path {} id {:08X} from {:08X} {:08X} {:08X} {:08X}", path, ctx.r3.u32, lr, lr2, lr3,
                lr4);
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

extern "C" void sub_8225FDB0(PPCContext& __restrict ctx, uint8_t* base) {
  if (!REXCVAR_GET(fable2_glyph_discovery)) {
    __imp__sub_8225FDB0(ctx, base);
    return;
  }
  const uint32_t texture = ctx.r3.u32, offset = ctx.r4.u32;
  const uint32_t lr = uint32_t(ctx.lr);
  const uint32_t frame = U32(base, ctx.r1.u32);
  const uint32_t lr2 = frame ? U32(base, frame - 8) : 0;
  const uint32_t frame2 = frame ? U32(base, frame) : 0;
  const uint32_t lr3 = frame2 ? U32(base, frame2 - 8) : 0;
  __imp__sub_8225FDB0(ctx, base);
  static std::atomic<uint32_t> logged{0};
  if (logged.fetch_add(1, std::memory_order_relaxed) >= 20000) return;
  const uint32_t word0 = U32(base, texture + 28), word1 = U32(base, texture + 32), word2 = U32(base, texture + 36);
  REXLOG_INFO("Fable II glyphs: header {:08X} {}x{} format {} given {:08X}, base {:08X} from {:08X} {:08X} {:08X}",
              texture, (word2 & 0x1FFF) + 1, ((word2 >> 13) & 0x1FFF) + 1, word1 & 0x3F, offset, word1 & 0xFFFFF000u, lr,
              lr2, lr3);
  (void)word0;
}

extern "C" void sub_82C64708(PPCContext& __restrict ctx, uint8_t* base) {
  if (!REXCVAR_GET(fable2_glyph_discovery)) {
    __imp__sub_82C64708(ctx, base);
    return;
  }
  const uint32_t id = ctx.r3.u32, out = ctx.r4.u32;
  const uint32_t lr = uint32_t(ctx.lr);
  __imp__sub_82C64708(ctx, base);
  if (!IsControllerId(id) || !out) return;
  const uint32_t handle = U32(base, out);
  const uint32_t vtable = handle ? U32(base, handle) : 0;
  REXLOG_INFO("Fable II glyphs: get {:08X} from {:08X} gives {:08X} (vtable {:08X}): {}", id, lr, handle, vtable,
              handle ? Words(base, handle, 48) : std::string());
}

namespace {
bool LogHandle(const uint8_t* base, const char* what, uint32_t path, uint32_t out, uint32_t lr) {
  if (!path || !out) return false;
  const uint32_t text = U32(base, path + 24) >= 8 ? U32(base, path + 4) : path + 4;
  const std::string name = text ? WidePath(base, text) : std::string();
  if (!HasController(name)) return false;
  const uint32_t handle = U32(base, out);
  const uint32_t vtable = handle ? U32(base, handle) : 0;
  REXLOG_INFO("Fable II glyphs: {} {} id {:08X} from {:08X} gives {:08X} (vtable {:08X}): {}", what, name,
              U32(base, path + 28), lr, handle, vtable,
              handle ? Words(base, handle, 48) : std::string());
  return true;
}
}  // namespace

extern "C" void sub_82C65D80(PPCContext& __restrict ctx, uint8_t* base) {
  if (!REXCVAR_GET(fable2_glyph_discovery)) {
    __imp__sub_82C65D80(ctx, base);
    return;
  }
  g_gets.fetch_add(1, std::memory_order_relaxed);
  const uint32_t out = ctx.r3.u32, path = ctx.r5.u32, lr = uint32_t(ctx.lr);
  __imp__sub_82C65D80(ctx, base);
  static std::atomic<uint32_t> logged{0};
  if (logged.load(std::memory_order_relaxed) < 400 && LogHandle(base, "cache get", path, out, lr)) {
    logged.fetch_add(1, std::memory_order_relaxed);
  }
}

extern "C" void sub_82B40BD0(PPCContext& __restrict ctx, uint8_t* base) {
  if (!REXCVAR_GET(fable2_glyph_discovery)) {
    __imp__sub_82B40BD0(ctx, base);
    return;
  }
  g_loads.fetch_add(1, std::memory_order_relaxed);
  const uint32_t out = ctx.r3.u32, path = ctx.r5.u32, lr = uint32_t(ctx.lr);
  __imp__sub_82B40BD0(ctx, base);
  LogHandle(base, "cache load", path, out, lr);
}

extern "C" void sub_82C66CC8(PPCContext& __restrict ctx, uint8_t* base) {
  if (!REXCVAR_GET(fable2_glyph_discovery)) {
    __imp__sub_82C66CC8(ctx, base);
    return;
  }
  g_entries.fetch_add(1, std::memory_order_relaxed);
  const uint32_t out = ctx.r3.u32, path = ctx.r5.u32, lr = uint32_t(ctx.lr);
  __imp__sub_82C66CC8(ctx, base);
  static std::atomic<uint32_t> logged{0};
  if (logged.load(std::memory_order_relaxed) < 400 && LogHandle(base, "cache entry", path, out, lr)) {
    logged.fetch_add(1, std::memory_order_relaxed);
  }
}
