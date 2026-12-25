// The HDR luminance histogram (sub_822AA628, called by sub_822AA2F0 once a frame), in native code.
//
// Arguments: r3 the luminance surface's description (+16/+20: the begin and end of its list of [first, end) float
// ranges, 8 bytes each), r4 the surface (Lock with sub_8228FF90, Unlock with sub_822C2628), r5 the result, f1 the
// exposure, r6 three fractions of the pixel count.
// The result: +0 the number of bins N, +4 the luminance range; +8 the histogram (1024 counts, cleared first),
// +0x1008 each bin's share of the pixels, +0x1808 the cumulative share, then the luminances of the three fractions'
// bins, the mean, the last bin used, the exposure and those bins' numbers.
// Each range is read in blocks of 16 floats (the last block whole, as the game reads it). A float is clamped to
// [the low clamp, N * the bin width], times 1 / the bin width, and converted with saturation (vctsxs) to its bin.
// --fable2_hdr_histogram (on by default; its verify: 0 different over 5581 calls) runs it natively;
// --fable2_hdr_histogram_verify runs the game's code, the native, then the game's code again on the same arguments
// and compares the result's 8244 bytes: the native differs only when it matches neither run of the game's (the GPU
// may write the surface between them). The counts are logged every 5 s.
#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/ppc/intrinsics.h>

#include <atomic>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstring>
#include <vector>

#include "any360/host/rexglue.h"
#include "any360/host/xdk_natives.h"

REXCVAR_DEFINE_BOOL(fable2_hdr_histogram, true, "Fable II", "The HDR luminance histogram in native code");
REXCVAR_DEFINE_BOOL(fable2_hdr_histogram_verify, false, "Fable II",
                    "Run the HDR luminance histogram both ways and compare the results");

extern "C" void __imp__sub_822AA628(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void sub_8228FF90(PPCContext& __restrict ctx, uint8_t* base);
extern "C" void sub_822C2628(PPCContext& __restrict ctx, uint8_t* base);

namespace {

constexpr uint32_t kConstants = 0x82099334;  // the game's float constants: +0 the mean's default, +384, +396
constexpr uint32_t kMinPixels = 0x82000D30;  // a double: fewer pixels than this keep the default mean
constexpr uint32_t kResultSize = 8244;
constexpr uint32_t kFrame = 2336;

using Clock = std::chrono::steady_clock;

struct Guest {
  any360::xdk::Memory mem;
  uint32_t U32(uint32_t a) const {
    uint32_t v;
    std::memcpy(&v, mem.Host(a), 4);
    return __builtin_bswap32(v);
  }
  uint64_t U64(uint32_t a) const {
    uint64_t v;
    std::memcpy(&v, mem.Host(a), 8);
    return __builtin_bswap64(v);
  }
  float F32(uint32_t a) const {
    const uint32_t v = U32(a);
    float f;
    std::memcpy(&f, &v, 4);
    return f;
  }
  void Store32(uint32_t a, uint32_t v) const {
    v = __builtin_bswap32(v);
    std::memcpy(mem.Host(a), &v, 4);
  }
  void StoreF32(uint32_t a, double d) const {
    const float f = float(d);
    uint32_t v;
    std::memcpy(&v, &f, 4);
    Store32(a, v);
  }
};

double Round(double d) { return double(float(d)); }

int64_t ToS64(double d) {
  return std::isnan(d) ? INT64_MIN : d > double(LLONG_MAX) ? LLONG_MAX : simde_mm_cvttsd_si64(simde_mm_set_sd(d));
}

double FromU32(uint32_t v) { return double(int64_t(v)); }

simde__m128 Splat(float f) { return simde_mm_set1_ps(f); }

int32_t Bin(simde__m128 x, simde__m128 lo, simde__m128 hi, simde__m128 scale) {
  const simde__m128i b = rex::ppc::simde_mm_vctsxs(
      simde_mm_mul_ps(simde_mm_min_ps(simde_mm_max_ps(x, lo), hi), scale));
  return simde_mm_cvtsi128_si32(b);
}

std::atomic<uint64_t> g_calls{0}, g_left{0}, g_verified{0}, g_different{0}, g_changed{0}, g_native_ns{0}, g_game_ns{0};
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
  const uint64_t calls = g_calls.exchange(0), left = g_left.exchange(0), verified = g_verified.exchange(0),
                 different = g_different.exchange(0), changed = g_changed.exchange(0),
                 native_ns = g_native_ns.exchange(0), game_ns = g_game_ns.exchange(0);
  REXLOG_INFO("Fable II: HDR histogram {} calls, {} left to the game's code, {} verified, {} different, {} with the "
              "surface changed between the game's two runs; {:.3f} ms native, {:.3f} ms the game's",
              calls, left, verified, different, changed, native_ns / 1e6, game_ns / 1e6);
}

// The native histogram; false (nothing done) for a bin count outside 4-1024 or bins outside the result.
bool Histogram(PPCContext& ctx, uint8_t* base) {
  namespace xdk = any360::host::rexglue::xdk;
  if (xdk::g_mode == xdk::Mode::kUnresolved) return false;
  const Guest g{{base, any360::host::rexglue::xdk::g_memory.physical_offset}};
  const uint32_t desc = ctx.r3.u32, surface = ctx.r4.u32, out = ctx.r5.u32, fractions = ctx.r6.u32;
  const double exposure = ctx.f1.f64;
  if (!any360::xdk::IsPlainMemory(out, kResultSize)) return false;
  const uint32_t bins = g.U32(out);
  if (int32_t(bins) < 4 || bins > 1024) return false;

  const double bin_width = Round(double(g.F32(out + 4)) / Round(FromU32(bins)));
  const double f9 = double(g.F32(kConstants + 396));
  const double scale = Round(f9 / bin_width);
  const float lo = g.F32(kConstants + 384), hi = float(Round(Round(FromU32(bins)) * bin_width));
  const simde__m128 vlo = Splat(lo), vhi = Splat(hi), vscale = Splat(float(scale));
  ctx.fpscr.enableFlushMode();
  const int32_t first = Bin(vlo, vlo, vhi, vscale), last = Bin(vhi, vlo, vhi, vscale);
  ctx.fpscr.disableFlushMode();
  if (!(float(scale) > 0.0f) || std::isnan(lo) || std::isnan(hi) || first < 0 || last > 2047 || first > last)
    return false;
  if (g.U32(desc + 16) > g.U32(desc + 20)) return false;

  const uint64_t caller_lr = ctx.lr;
  const uint32_t caller_sp = ctx.r1.u32, sp = caller_sp - kFrame;
  g.Store32(sp, caller_sp);
  ctx.r1.u64 = sp;
  ctx.r3.u64 = sp + 96;
  ctx.r4.u64 = surface;
  ctx.r5.u64 = 0;
  ctx.r6.u64 = 16;
  ctx.lr = 0x822AA65C;
  sub_8228FF90(ctx, base);
  const uint32_t pitch = g.U32(sp + 96), rows = g.U32(sp + 100), bits = g.U32(sp + 108);
  const uint32_t pixels = uint32_t(int64_t(int32_t(rows)) * int64_t(int32_t(pitch)));
  const uint32_t hist = out + 8;
  std::memset(g.mem.Host(hist), 0, 4096);

  uint32_t counts[2048];
  std::memset(counts + first, 0, (last - first + 1) * 4);
  ctx.fpscr.enableFlushMode();
  const uint32_t ranges_end = g.U32(desc + 20);
  for (uint32_t r = g.U32(desc + 16); r != ranges_end; r += 8) {
    uint32_t at = g.U32(r), end = g.U32(r + 4);
    if (at >= end) continue;
    uint32_t block = (bits + at * 4) & ~0xFu;
    do {
      for (uint32_t q = 0; q < 4; ++q) {
        const simde__m128i raw =
            simde_mm_loadu_si128(reinterpret_cast<const simde__m128i*>(g.mem.Host(block + q * 16)));
        const simde__m128 x = simde_mm_castsi128_ps(simde_mm_shuffle_epi8(
            raw, simde_mm_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12)));
        const simde__m128i b = rex::ppc::simde_mm_vctsxs(
            simde_mm_mul_ps(simde_mm_min_ps(simde_mm_max_ps(x, vlo), vhi), vscale));
        alignas(16) int32_t idx[4];
        simde_mm_store_si128(reinterpret_cast<simde__m128i*>(idx), b);
        ++counts[idx[0]];
        ++counts[idx[1]];
        ++counts[idx[2]];
        ++counts[idx[3]];
      }
      block += 64;
      at += 16;
    } while (at < end);
  }
  ctx.fpscr.disableFlushMode();
  for (int32_t i = first; i <= last; ++i)
    if (counts[i]) g.Store32(hist + uint32_t(i) * 4, g.U32(hist + uint32_t(i) * 4) + counts[i]);

  const uint32_t texture = g.U32(surface + 4);
  ctx.r3.u64 = texture;
  ctx.r4.u64 = g.U32(texture + 32) & 0xFFFFF000u;
  ctx.r5.u64 = g.U32(texture + 48) & 0xFFFFF000u;
  ctx.f0.f64 = bin_width;
  ctx.f8.f64 = scale;
  ctx.f9.f64 = f9;
  ctx.lr = 0x822AA8AC;
  sub_822C2628(ctx, base);
  const double width = ctx.f0.f64, unit = ctx.f8.f64, one = ctx.f9.f64;

  const double total_pixels = Round(FromU32(pixels));
  const uint32_t t0 = uint32_t(ToS64(Round(total_pixels * double(g.F32(fractions)))));
  const uint32_t t1 = uint32_t(ToS64(Round(double(g.F32(fractions + 4)) * total_pixels)));
  const uint32_t t2 = uint32_t(ToS64(Round(double(g.F32(fractions + 8)) * total_pixels)));
  const double share = Round(one / total_pixels);
  uint32_t b0 = 0, b1 = 0, b2 = 0, used = 0, seen = 0, weighted = 0;
  for (uint32_t i = 0; i < bins; ++i) {
    const uint32_t c = g.U32(hist + i * 4);
    if (seen < t0) b0 = i;
    if (seen < t1) b1 = i;
    if (seen < t2) b2 = i;
    if (c) used = i;
    seen += c;
    weighted += c * i;
    g.StoreF32(out + 4104 + i * 4, Round(Round(FromU32(c)) * share));
    g.StoreF32(out + 6152 + i * 4, Round(Round(FromU32(seen)) * share));
  }

  const double l0 = Round(Round(FromU32(b0)) * width), l1 = Round(Round(FromU32(b1)) * width);
  const double l2 = Round(Round(FromU32(b2)) * width), lu = Round(Round(FromU32(used)) * width);
  g.StoreF32(out + 8200, l0);
  g.StoreF32(out + 8208, l1);
  g.StoreF32(out + 8212, l2);
  g.StoreF32(out + 8216, lu);
  double min_pixels;
  {
    const uint64_t v = g.U64(kMinPixels);
    std::memcpy(&min_pixels, &v, 8);
  }
  const double mean_luminance = Round(Round(FromU32(weighted)) * width);
  g.StoreF32(out + 8204, Round(mean_luminance / Round(FromU32(seen))));
  if (!(FromU32(seen) > min_pixels)) g.StoreF32(out + 8204, double(g.F32(kConstants)));

  const double gain = Round(one / exposure);
  const double mean = Round(double(g.F32(out + 8204)) * gain);
  g.StoreF32(out + 8220, exposure);
  g.Store32(out + 8224, b0);
  g.Store32(out + 8232, b1);
  g.Store32(out + 8236, b2);
  g.Store32(out + 8240, used);
  g.StoreF32(out + 8204, mean);
  g.StoreF32(out + 8200, Round(gain * l0));
  g.StoreF32(out + 8208, Round(gain * l1));
  g.StoreF32(out + 8212, Round(gain * l2));
  g.StoreF32(out + 8216, Round(gain * lu));
  g.Store32(out + 8228, uint32_t(ToS64(Round(unit * mean))));

  ctx.r1.u64 = caller_sp;
  ctx.lr = caller_lr;
  return true;
}

}  // namespace

extern "C" void sub_822AA628(PPCContext& __restrict ctx, uint8_t* base) {
  if (!REXCVAR_GET(fable2_hdr_histogram) && !REXCVAR_GET(fable2_hdr_histogram_verify)) {
    __imp__sub_822AA628(ctx, base);
    return;
  }
  g_calls.fetch_add(1, std::memory_order_relaxed);
  if (!REXCVAR_GET(fable2_hdr_histogram_verify)) {
    if (!Histogram(ctx, base)) {
      g_left.fetch_add(1, std::memory_order_relaxed);
      __imp__sub_822AA628(ctx, base);
    }
    return;
  }
  const Guest g{{base, any360::host::rexglue::xdk::g_memory.physical_offset}};
  const uint32_t out = ctx.r5.u32;
  const PPCContext entry = ctx;
  std::vector<uint8_t> before(kResultSize), first(kResultSize), native(kResultSize);
  std::memcpy(before.data(), g.mem.Host(out), kResultSize);
  __imp__sub_822AA628(ctx, base);
  std::memcpy(first.data(), g.mem.Host(out), kResultSize);
  std::memcpy(g.mem.Host(out), before.data(), kResultSize);
  ctx = entry;
  const auto t0 = Clock::now();
  const bool done = Histogram(ctx, base);
  const auto t1 = Clock::now();
  if (done) {
    std::memcpy(native.data(), g.mem.Host(out), kResultSize);
    std::memcpy(g.mem.Host(out), before.data(), kResultSize);
    ctx = entry;
  } else {
    g_left.fetch_add(1, std::memory_order_relaxed);
  }
  const auto t2 = Clock::now();
  __imp__sub_822AA628(ctx, base);
  const auto t3 = Clock::now();
  if (done) {
    const uint8_t* last = g.mem.Host(out);
    const bool changed = std::memcmp(first.data(), last, kResultSize) != 0;
    if (changed) g_changed.fetch_add(1, std::memory_order_relaxed);
    g_verified.fetch_add(1, std::memory_order_relaxed);
    if (std::memcmp(native.data(), last, kResultSize) != 0 &&
        std::memcmp(native.data(), first.data(), kResultSize) != 0) {
      if (g_different.fetch_add(1, std::memory_order_relaxed) < 8) {
        for (uint32_t o = 0; o < kResultSize; o += 4)
          if (std::memcmp(native.data() + o, last + o, 4) != 0) {
            REXLOG_WARN("Fable II: HDR histogram differs from +{:#x} (native {:08x}, the game's {:08x} and {:08x})", o,
                        __builtin_bswap32(*reinterpret_cast<const uint32_t*>(native.data() + o)),
                        __builtin_bswap32(*reinterpret_cast<const uint32_t*>(first.data() + o)), g.U32(out + o));
            break;
          }
      }
    }
    g_native_ns.fetch_add(uint64_t(std::chrono::nanoseconds(t1 - t0).count()), std::memory_order_relaxed);
    g_game_ns.fetch_add(uint64_t(std::chrono::nanoseconds(t3 - t2).count()), std::memory_order_relaxed);
  }
  LogCounts();
}
// Recorded as a binding, so the verify report names it and coverage counts it.
ANY360_XDK_BOUND(822AA628, Fable2HdrHistogram)
