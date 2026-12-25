# Fable II: roadmap

Generated on 2026-12-25 with [PROGRESS.md](PROGRESS.md). The rewrite is done when nothing of the Xbox 360 or of ReXGlue's runtime is left under the game: every system call on `any360::sys`, graphics on `any360::gfx`, Any360 as the host, and the game's code as portable C++. Steps are in working order; each lists what it still needs.

## 1. System calls on any360::sys

240 of 254 imports run on `any360::sys`; 14 do not yet.

| Group | Calls to switch | Opt-in | Ready in Any360 | In Any360, not bound | Missing in Any360 |
|---|---|---|---|---|---|
| xam | 3 | 0 | 0 | 0 | 3 |
| video | 11 | 0 | 0 | 11 | 0 |

<details><summary>xam: 3 calls</summary>

`NetDll_XNetGetConnectStatus` (stub) `NetDll_XNetRegisterKey` (stub) `NetDll_XNetUnregisterKey` (stub)

</details>

<details><summary>video: 11 calls</summary>

`VdEnableDisableClockGating` (unbound) `VdGetCurrentDisplayGamma` (unbound) `VdGetCurrentDisplayInformation` (unbound) `VdIsHSIOTrainingSucceeded` (unbound) `VdPersistDisplay` (unbound) `VdQueryVideoFlags` (unbound) `VdQueryVideoMode` (unbound) `VdRetrainEDRAM` (unbound) `VdRetrainEDRAMWorker` (unbound) `VdSetDisplayMode` (unbound) `XGetVideoMode` (unbound)

</details>

## 2. Graphics on any360::gfx

The title draws through `any360::gfx`: by default (`--any360_gpu=false` for ReXGlue's GPU).

GPU features `any360::gfx` does not handle yet (1 of 286; none stops this title today, each is one a title may need):

| Family | Features |
|---|---|
| texture formats | k_1_REVERSE |

## 3. Any360 as the host

Shared by every title (Any360's own roadmap); the title follows once they land.

| Any360 step | What | State |
|---|---|---|
| 11 | third and fourth titles (Test Drive Unlimited, Sonic 06) | partial: Test Drive Unlimited boots to its title screen with all eight groups on `any360::sys` and no call reaching the runtime; gameplay, saves and sound not checked yet; Sonic 06 not started |
| 12 | paths no title took yet: `XMA*` decoding, STFS packages, several users, guide UIs, Live offline, xbdm | partial: 850 of 2,914 exports native with scenario tests; the reference stubs sorted ([docs/SYS_STUBS.md](https://github.com/GaetanVigner/Any360/blob/main/docs/SYS_STUBS.md)): none left to implement, all 114 Xenia stubs too answered natively (avatars, media, profile and user, content, information, Kinect, settings and others, guide screens, modules, input, network and notifications, the SMC and the last ones) (2 object and module calls, 10 content, network, callback and thread look-up calls, 9 language, memory, Xapi, IPTV and LZX decompression calls, 24 cryptography and key calls, 14 Win32 forms, 19 XAM information calls, 11 kernel calls, 16 guide and Kinect calls and 17 profile calls done), 255 debug only, 1,799 never seen |
| 13 | Any360's own host: XEX loader, address space, threads, guest dispatch, MMIO, devices | not started |
| 14 | the platform layer: window, input, audio, presenter on Windows and Linux (Steam Deck) | partial: SDL3 audio output only |
| 15 | graphics through `any360::gfx` only, no `rexgpu-xenos` | partial: three titles draw through `any360::gfx`, the GPU session's plan in [docs/GFX.md](https://github.com/GaetanVigner/Any360/blob/main/docs/GFX.md) |
| 16 | porting a new title: a converter served from GitHub (as AnyPS5) and built into the cross-platform launcher, from a XEX to a running build with no title-specific code in Any360 | not started |

## 4. Library and middleware code

SDK code linked into the executable is not decompiled: Any360 provides the same service natively and the whole range goes.

| Library range | Functions | Instructions | Replaced | Verified in the sandbox | Left |
|---|---|---|---|---|---|
| XDK D3DX and XGraphics (shader compiler) | 4,253 | 517,222 | 0 | 0 | 4,253 |
| libpng and zlib | 346 | 34,216 | 0 | 0 | 346 |
| XDK audio (XAudio, XMA) | 478 | 33,716 | 5 | 0 | 473 |
| C runtime (CRT) | 568 | 31,476 | 9 | 0 | 559 |
| XDK D3D runtime | 408 | 24,280 | 9 | 0 | 399 |
| XDK Xbox Live and voice (XOnline, XHV) | 387 | 22,831 | 0 | 0 | 387 |
| XAPI (Win32 layer over the kernel and XAM) | 280 | 14,601 | 2 | 0 | 278 |
| zlib 1.2.3 | 37 | 6,788 | 0 | 0 | 37 |
| library functions among the game code | 51 | 2,137 | 21 | 0 | 30 |

The studio's engine, code several of its titles share, is rewritten in Any360 (`layer/engines/`), not in the port. These are the functions recognised so far; the rest of the engine still counts as game code.

| Engine | Functions recognised | Instructions | Rewritten in Any360 | Left |
|---|---|---|---|---|
| lionhead engine | 5 | 1,723 | 5 | 0 |

Third-party middleware the game links (physics, AI, scripting, video and the like) is neither the game's own code nor something Any360 provides. It is not rewritten function by function: it stays recompiled, or is replaced by the vendor's library for the target platform (or an open implementation) once the game's code around it is portable.

| Middleware | Functions | Instructions |
|---|---|---|
| Havok Physics 5.1.0 | 4,885 | 309,946 |
| Kynapse (AI) (version not established) | 1,807 | 117,853 |
| Lua 5.1.2 | 808 | 54,395 |
| Bink video | 104 | 15,089 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaV_execute | 1 | 1,143 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaD_precall | 1 | 190 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaV_settable | 1 | 141 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaS_newlstr (patched: MurmurHash2 constant 0x5BD1E995) | 1 | 97 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaV_gettable | 1 | 88 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaD_poscall | 1 | 82 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaH_next | 1 | 82 |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_setmetatable | 1 | 76 |
| Lua 5.1.2 (hot copy patched by Lionhead): lapi (luaC_checkGC then a new object; calls Lionhead 821E51D0) | 1 | 73 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaH_get | 1 | 60 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaC_step | 1 | 52 |
| Lua 5.1.2 (hot copy patched by Lionhead): lapi/lauxlib (userdata check through lua_getmetatable) | 1 | 47 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaD_call | 1 | 47 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaH_getnum | 1 | 45 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaO_rawequalObj | 1 | 43 |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_getmetatable | 1 | 39 |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_getfield | 1 | 36 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaH_set | 1 | 36 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaV_tonumber (called by lua_tonumber) | 1 | 32 |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_rawequal | 1 | 28 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaT_gettmbyobj | 1 | 26 |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_touserdata | 1 | 25 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaH_getstr | 1 | 25 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaM_realloc_ | 1 | 24 |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_next | 1 | 24 |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_tonumber | 1 | 22 |
| Lua 5.1.2 (hot copy patched by Lionhead): luaT_gettm | 1 | 22 |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_rawgeti | 1 | 22 |
| Lua 5.1.2 (hot copy patched by Lionhead): lapi (index2adr, LUA_TNONE test) | 1 | 22 |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_type | 1 | 18 |
| Lua 5.1.2 (hot copy patched by Lionhead): lua_pushvalue | 1 | 17 |

## 5. Game code as portable C++

45,907 of 45,907 game functions are still recompiled PowerPC. The list, function by function, is [functions.csv](functions.csv) (state `recompiled` or `verified`). By module, largest first:

| Module | Functions left | Instructions left | Rewritten | Verified |
|---|---|---|---|---|
| default.xex (the game) | 45,907 | 3,311,128 | 0 | 0 |

Order of work: symbol recovery and library recognition first (they shrink this list), then leaf functions (no calls: each is checked alone), then their callers, module by module; every rewrite is bound over the recompiled function and proven equal in the guest sandbox before it replaces it (Any360's `pipeline/any360.py <title> select | decompile | bind | verify`).

## 6. This title

- the first quest in Bowerstone Old Town, then the rest of the opening

## Known problems

- on Any360 0.1.922: title screen, main menu, New Game, character choice, the loading screen, the intro video and Bowerstone Old Town at 30 FPS with no draw left undrawn and no known picture fault; the hero walks, runs and turns the camera; the C runtime natives bound (0 different over 44 million checked calls); the first quest not reached yet
