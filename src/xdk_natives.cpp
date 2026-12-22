// Fable II's XDK library functions done by Any360's host code (any360/host/xdk_natives.h), beside the C runtime
// functions and the D3D GPU wait step that any360_bind_xdk_crt finds on its own (CMakeLists.txt). Each binding keeps
// the function's own code as its fallback; --any360_xdk_natives=false runs the functions' own code alone. Each
// address is the function with the same instructions as the one Mirror's Edge, Test Drive Unlimited or Crackdown
// binds (Any360's db/xdk.json).
// The D3D state setters read the device's fields through this runtime's layout (src/d3d_layout.h, generated from
// Any360's titles/fable2/d3d_layout.json); one that reads a field the layout does not map stays unbound.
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
// XAudio's mix (xdk::XAudioMix): lock 0x83337070, XMemSet sub_822BA2F8 steps by the global 0x832EFE8C; vmaddfp split
// (tools/xaudio_bindings.py fable2). The mix ramp sub_82CD8E38 has another form than the native ramp's: its own code.
ANY360_XDK_BIND_XAUDIO_MIX(82CD8F58, 0x83337070, 0x832EFE8C, kSplit)
// XAudio's I3DL2 reverb (xdk::XAudioI3dl2Reverb), build A; vmaddfp split.
ANY360_XDK_BIND_XAUDIO_I3DL2(82CD6010, kA, kSplit)

// The C runtime functions tools/xdk_crt.py does not find by signature here (any360_xdk_verify in game: 0 different;
// any360_xdk_bench walking in Bowerstone: strrchr 2.3x, wcsncpy 4.9x, wcscmp 1.4x). strchr 82CA3980 and mbtowc 82CB81C8
// run their own code.
ANY360_XDK_BIND(82CA70C0, CrtStrrchr)
ANY360_XDK_BIND(82CA99C8, CrtStrncat)
ANY360_XDK_BIND(82CA9A18, CrtWcscmp)
ANY360_XDK_BIND(82CAAAC8, CrtWcsncpy)

// Recognised by the libs-handler: the same instructions as another title's bound native (Any360
// tools/native_recognise.py, F:\Crackdown\scratch\fable2-full-bind\bind.md). They run natively by default;
// --any360_xdk_verify compares each call with the title's code.
ANY360_XDK_BIND(822CD828, CrtStrncpy)
ANY360_XDK_BIND(8217AB30, CrtWcslen)
ANY360_XDK_BIND(82CC1C70, XapiGetLastError)
ANY360_XDK_BIND(82CC1C20, XapiSetLastError)
ANY360_XDK_BIND(821FABA0, D3dState<::any360::host::rexglue::xdk::d3d_state::ResourceType>)
ANY360_XDK_BIND(821FAFF8, D3dState<::any360::host::rexglue::xdk::d3d_state::FormatBlock>)
ANY360_XDK_BIND(821FAA08, D3dState<::any360::host::rexglue::xdk::d3d_state::TextureDimensions>)
ANY360_XDK_BIND(8226B018, D3dState<::any360::host::rexglue::xdk::d3d_state::ZWriteEnable>)
