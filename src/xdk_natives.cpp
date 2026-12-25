// Fable II's XDK library functions done by Any360's host code (any360/host/xdk_natives.h), beside the C runtime
// functions and the D3D GPU wait step that any360_bind_xdk_crt finds on its own (CMakeLists.txt). Each binding keeps
// the function's own code as its fallback; --any360_xdk_natives=false runs the functions' own code alone. Each
// address is the function with the same instructions as the one Mirror's Edge, Test Drive Unlimited or Crackdown
// binds (Any360's db/xdk.json).
// The D3D state setters read the device's fields through this runtime's layout (d3d_layout.h, which the build writes from
// Any360's titles/fable2/d3d_layout.json); one that reads a field the layout does not map stays unbound.
#include "any360/host/d3d_draw.h"
#include "any360/host/xdk_natives.h"
#include "d3d_layout.h"

// The D3D device layout of this title's runtime, set before the title's first D3D call.
[[maybe_unused]] static const bool kD3dLayoutSet =
    (::any360::host::rexglue::xdk::SetD3dLayout(fable2_d3d::kLayout), true);

// The D3D runtime's append to a recording buffer (data, used, capacity, most used, error).
ANY360_XDK_BIND(82B93150, D3dBufferAppend)
// SetRenderState_ViewportEnable: PA_CL_VTE_CNTL at 10572, the clip disable in the word at 10564, the state's dirty bits
// 0x20 and 0x80 (read in sub_82B90FC0's own code; the layout pairs the same two fields).
ANY360_XDK_BIND(82B90FC0, D3dState<::any360::host::rexglue::xdk::d3d_state::ViewportEnable>)
// XAudio's mix (xdk::XAudioMix): lock 0x83337070, XMemSet sub_822BA2F8 steps by the global 0x832EFE8C; vmaddfp fused
// (tools/xaudio_bindings.py fable2).
ANY360_XDK_BIND_XAUDIO_MIX(82CD8F58, 0x83337070, 0x832EFE8C, kFused)
// XAudio's mix ramp (xdk::XAudioMixRamp), the mix's callee: form B.
ANY360_XDK_BIND_XAUDIO_MIX_RAMP(82CD8E38, kB, kFused)
// XAudio's I3DL2 reverb (xdk::XAudioI3dl2Reverb), build A; vmaddfp fused.
ANY360_XDK_BIND_XAUDIO_I3DL2(82CD6010, kA, kFused)
// XAudio's process of an I3DL2 effect (xdk::XAudioI3dl2Process): the mix's lock, then the reverb bound above.
ANY360_XDK_BIND_XAUDIO_I3DL2_PROCESS(82CD7788, 0x83337070, 82CD6010)
// XAudio's submit of its XMA contexts (xdk::XAudioXmaSubmit), no stack slots.
ANY360_XDK_BIND_XAUDIO_XMA_SUBMIT(82CD42B8, kNone)

// The C runtime functions tools/xdk_crt.py does not find by signature here (any360_xdk_verify in game: 0 different;
// any360_xdk_bench walking in Bowerstone: strrchr 2.3x, wcsncpy 4.9x, wcscmp 1.4x). mbtowc 82CB81C8 runs its own code.
ANY360_XDK_BIND(82CA70C0, CrtStrrchr)
ANY360_XDK_BIND(82CA99C8, CrtStrncat)
ANY360_XDK_BIND(82CA9A18, CrtWcscmp)
ANY360_XDK_BIND(82CAAAC8, CrtWcsncpy)
ANY360_XDK_BIND(82CA3980, CrtStrchr)

// Proven off-game by fn-handler against this title's own code through the PowerPC ABI (0 different, >= 1x, 0 B a
// call; Any360 docs/perf/archive/2026-12-22-fable2-recognised/) and checked in game with any360_xdk_verify.
// CRT
ANY360_XDK_BIND(8217AB30, CrtWcslen)                 // wcslen  1.8-15x
ANY360_XDK_BIND(822CD828, CrtStrncpy)                // strncpy 1.8-53x
ANY360_XDK_BIND(82200D48, CrtFinite)                 // _finite 2.0x
ANY360_XDK_BIND(822050E0, CrtIsnan)                  // _isnan 3.2x
ANY360_XDK_BIND(821FE2F0, CrtGetExp)                 // _get_exp 1.9x
static const ::any360::host::rexglue::xdk::CrtParseBuild kParse_82CA3B30{0x832EF368, false, 3, -1, -1, -1, 10u, 0u, 23};
ANY360_XDK_BIND_WITH(82CA3B30, CrtParseNative, &kParse_82CA3B30)   // atoi 2.4-3.0x
static const ::any360::host::rexglue::xdk::CrtParseBuild kParse_82CA5FF0{0x832EF368, false, 4, 5, 6, 7, 0u, 0u, 23};
ANY360_XDK_BIND_WITH(82CA5FF0, CrtParseNative, &kParse_82CA5FF0)   // strtol core
static const ::any360::host::rexglue::xdk::CrtParseBuild kParse_82CA62E0{0x832EF368, false, 3, 4, 5, -1, 0u, 0u, 23};
ANY360_XDK_BIND_WITH(82CA62E0, CrtParseNative, &kParse_82CA62E0)   // strtol 1.6-2.7x
static const ::any360::host::rexglue::xdk::CrtParseBuild kParse_82CA6300{0x832EF368, false, 3, 4, 5, -1, 0u, 1u, 23};
ANY360_XDK_BIND_WITH(82CA6300, CrtParseNative, &kParse_82CA6300)   // strtoul (proven 0.1.1439)
static const ::any360::host::rexglue::xdk::CrtParseBuild kParse_82D519A8{0x832EF368, false, 3, -1, -1, -1, 0u, 1u, 23};
ANY360_XDK_BIND_WITH(82D519A8, CrtParseNative, &kParse_82D519A8)   // strtoul(string, null, 0) (proven 0.1.1439)
// XAPI
ANY360_XDK_BIND(82CC1C70, XapiGetLastError)          // 1.17-1.20x
ANY360_XDK_BIND(82CC1C20, XapiSetLastError)          // 1.18-1.21x
// D3D (the fields they read: d3d_layout.h)
ANY360_XDK_BIND(8226B018, D3dState<::any360::host::rexglue::xdk::d3d_state::ZWriteEnable>)         // 1.3x
ANY360_XDK_BIND(821FABA0, D3dState<::any360::host::rexglue::xdk::d3d_state::ResourceType>)         // 1.2-1.3x
ANY360_XDK_BIND(821FAFF8, D3dState<::any360::host::rexglue::xdk::d3d_state::FormatBlock>)          // 1.5x
ANY360_XDK_BIND(821FAA08, D3dState<::any360::host::rexglue::xdk::d3d_state::TextureDimensions>)    // 1.23-1.25x
ANY360_XDK_BIND(821DC600, D3dState<::any360::host::rexglue::xdk::d3d_state::BlendEnable>)          // 2.2x
ANY360_XDK_BIND(82B908D0, D3dState<::any360::host::rexglue::xdk::d3d_state::SeparateAlphaBlend>)   // 1.9-2.1x
ANY360_XDK_BIND(822225C8, D3dState<::any360::host::rexglue::xdk::d3d_state::SetIndices>)           // 1.17-1.30x
ANY360_XDK_BIND(82B91278, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kPrimitiveResetIndex>>)  // 1.4x
ANY360_XDK_BIND(822C0948, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kHiZControlByte1>>)     // 1.2-1.3x
ANY360_XDK_BIND(821BFFF0, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kZFunc>>)               // 1.5x
ANY360_XDK_BIND(82B90B18, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kTwoSidedStencilMode>>) // 1.5-1.6x
ANY360_XDK_BIND(822A5F40, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kStencilFunc>>)         // 1.2x
ANY360_XDK_BIND(82188388, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kStencilFail>>)         // 1.5x
ANY360_XDK_BIND(8229A778, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kStencilPass>>)         // 1.2-1.3x
ANY360_XDK_BIND(821883B0, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kStencilZFail>>)        // 1.4x
ANY360_XDK_BIND(82B90B90, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kCcwStencilFunc>>)      // 1.3x
ANY360_XDK_BIND(82B90BC0, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kCcwStencilFail>>)      // 1.4-1.5x
ANY360_XDK_BIND(82B90C30, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kCcwStencilPass>>)      // 1.2x
ANY360_XDK_BIND(82B90BF8, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kCcwStencilZFail>>)     // 1.4x
ANY360_XDK_BIND(822C08C0, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kWrap0>>)               // 1.15-1.24x
ANY360_XDK_BIND(821884C0, D3dState<::any360::host::rexglue::xdk::d3d_state::Field<::any360::xdk::d3d_fields::kWrap7>>)               // 1.2x
// Proven on this title's own code by Any360 0.1.1439's own-code checks (NATIVES_TRACKING.md, Fable II rows):
// floor 8222C3E8 20,000 and ceil 822955C0 20,000, strtoul 82CA6300 23,373 and 82D519A8 24,757, 0 different.
// Floor and ceil run natively by default (CrtFloorNative / CrtCeilNative are checked handlers).
ANY360_XDK_BIND(8222C3E8, CrtFloorNative)   // floor 3.0x, every bit pattern 0 different
ANY360_XDK_BIND(822955C0, CrtCeilNative)    // ceil 2.5x, every bit pattern 0 different

// D3D_LinkShaders in Any360's d3d_draw, in this runtime's form (tools/d3d_link_shaders.py: arguments from r3, no
// no-link byte tested, counts word +20, first output word 9); its own code when it declines. Proven by its self-test
// case (d3d_cases.cpp, link_shaders).
ANY360_D3D_BIND(82B9D618, LinkShadersWith<3, ::any360::host::rexglue::d3d_draw::kNoLinkByteUnread, 20, 9>)
