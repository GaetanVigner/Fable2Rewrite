// Fable II's library functions bound by hand, beside the ones any360_bind_xdk_crt finds (CMakeLists.txt).
#include "any360/host/xdk_natives.h"

// The title's most-called memcpy; its signature is not in tools/xdk_crt_signatures.json yet.
ANY360_XDK_BIND(82CA2C60, CrtMemcpy)
