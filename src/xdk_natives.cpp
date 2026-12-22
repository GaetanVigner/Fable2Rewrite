// Fable II's XDK library functions done by Any360's host code (any360/host/xdk_natives.h), beside the C runtime
// functions any360_bind_xdk_crt finds on its own (CMakeLists.txt). Each binding keeps the function's own code as its
// fallback; --any360_xdk_natives=false runs the functions' own code alone. Each address is the function with the same
// instructions as the one Mirror's Edge, Test Drive Unlimited or Crackdown binds (Any360's db/xdk.json).
// The D3D state setters read the device's fields through this runtime's layout (src/d3d_layout.h, generated from
// Any360's titles/fable2/d3d_layout.json); one that reads a field the layout does not map stays unbound.
#include "any360/host/xdk_natives.h"
#include "d3d_layout.h"

// The D3D device layout of this title's runtime, set before the title's first D3D call.
[[maybe_unused]] static const bool kD3dLayoutSet =
    (::any360::host::rexglue::xdk::SetD3dLayout(fable2_d3d::kLayout), true);

// The D3D runtime's GPU wait step (eight db16cyc pauses, the device's stop flag, the ring's read pointer, the hang
// check): its callers loop on it while the GPU has not passed a ring position or written a fence, which recompiled
// spins a processor (24% of the processor time walking in Bowerstone). It sleeps until the GPU moves on instead
// (any360_d3d_wait_sleep). Its own code runs first; it reads no device field of its own.
ANY360_XDK_BIND(82B9BF90, D3dGpuWaitStep)
// The D3D runtime's append to a recording buffer (data, used, capacity, most used, error).
ANY360_XDK_BIND(82B93150, D3dBufferAppend)
// SetRenderState_ViewportEnable: PA_CL_VTE_CNTL at 10572, the clip disable in the word at 10564, the state's dirty bits
// 0x20 and 0x80 (read in sub_82B90FC0's own code; the layout pairs the same two fields).
ANY360_XDK_BIND(82B90FC0, D3dState<::any360::host::rexglue::xdk::d3d_state::ViewportEnable>)

// The C runtime functions tools/xdk_crt.py does not find by signature here (any360_xdk_verify in game: 0 different;
// any360_xdk_bench walking in Bowerstone: strrchr 2.5x, wcsncpy 4.7x, wcscmp 1.5x, mbtowc 1.0x). strchr 82CA3980 is
// left to its own code: 37 ns a call against the host routine's 63 over 21,000 calls.
ANY360_XDK_BIND(82CA70C0, CrtStrrchr)
ANY360_XDK_BIND(82CA99C8, CrtStrncat)
ANY360_XDK_BIND(82CA9A18, CrtWcscmp)
ANY360_XDK_BIND(82CAAAC8, CrtWcsncpy)
ANY360_XDK_BIND(82CB81C8, CrtMbtowc)
