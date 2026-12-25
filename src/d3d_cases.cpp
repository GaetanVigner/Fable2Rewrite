// D3D self-test cases (any360_d3d_selftest, Any360's docs/D3D.md) for the binds Any360 has no generic case for.
#include <cstdint>
#include <random>

#include "any360/host/d3d_cases.h"
#include "any360/host/d3d_draw.h"
#include "any360/host/d3d_selftest.h"
#include "any360/host/xdk_natives.h"

// The recording buffer's append (xdk::D3dBufferAppend, 82B93150): r3 the buffer {+0 data, +4 used, +8 capacity,
// +12 most used, +16 error}, r4 the source (0: nothing to copy), r5 the bytes. All of it in the case's scratch, the
// buffer, the destination and the source apart (the replacement declines overlaps): copies that fit, a capacity of 0
// (counting only), one exactly full, one a byte short (the error), no source; r3 compared. Mirror's Edge's case
// (its 6627568), until Any360's d3d_cases.h has it.
namespace any360::host::rexglue::d3d {
struct FableBufferAppend {
  static bool Native(PPCContext& ctx, uint8_t*) {
    uint32_t r3;
    if (!any360::xdk::D3dBufferAppend(SelfTestMemory(), ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, r3)) return false;
    ctx.r3.u64 = r3;
    return true;
  }
  static void Setup(CallSetup& s, PPCContext& ctx) {
    std::mt19937_64& rng = *s.rng;
    const uint32_t buffer = s.scratch + 0x40 + 4 * uint32_t(rng() % 16);
    const uint32_t data = s.scratch + 0x1000 + uint32_t(rng() % 16);
    const uint32_t used = rng() % 4 == 0 ? 0 : uint32_t(rng() % 0x10000);
    uint32_t bytes = 0;
    switch (rng() % 4) {
      case 0: bytes = uint32_t(rng() % 16); break;
      case 1: bytes = uint32_t(rng() % 256); break;
      case 2: bytes = uint32_t(rng() % 4096); break;
      default: bytes = uint32_t(rng() % 0x8000); break;
    }
    uint32_t capacity = 0;
    switch (rng() % 6) {
      case 0: capacity = 0; break;
      case 1: capacity = used + bytes; break;
      case 2: capacity = used + bytes ? used + bytes - 1 : 0; break;
      case 3: capacity = uint32_t(rng() % 0x20000); break;
      default: capacity = 0x20000; break;
    }
    uint32_t most = 0;
    switch (rng() % 3) {
      case 0: most = used; break;
      case 1: most = used + bytes + uint32_t(rng() % 64); break;
      default: most = uint32_t(rng() % 0x20000); break;
    }
    Put32(s, buffer + 0, data);
    Put32(s, buffer + 4, used);
    Put32(s, buffer + 8, capacity);
    Put32(s, buffer + 12, most);
    Put32(s, buffer + 16, rng() % 2 ? 0 : uint32_t(rng()));
    ctx.r3.u64 = buffer;
    ctx.r4.u64 = rng() % 8 == 0 ? 0 : s.scratch + 0x20000 + uint32_t(rng() % 0x1000);
    ctx.r5.u64 = bytes;
  }
  static constexpr const char* (*Differs)(const PPCContext&, const PPCContext&) = nullptr;
};
}  // namespace any360::host::rexglue::d3d
extern "C" void __imp__sub_82B93150(PPCContext& __restrict ctx, uint8_t* base);
ANY360_D3D_CASE(buffer_append, "buffer append", __imp__sub_82B93150, FableBufferAppend);

// D3D_LinkShaders (82B9D618) on its own, in this runtime's form.
extern "C" void __imp__sub_82B9D618(PPCContext& __restrict ctx, uint8_t* base);
ANY360_D3D_CASE(link_shaders, "D3D_LinkShaders", __imp__sub_82B9D618,
                state::ShaderLinkWith<3, ::any360::host::rexglue::d3d_draw::kNoLinkByteUnread, 20, 9>);
