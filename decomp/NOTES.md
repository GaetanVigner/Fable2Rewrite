# Fable II decomp notes

Ghidra project: F:\Fable2\re\ghidra-project\fable2-seeded (Any360 pipeline/any360.py fable2 import, 60,355 functions
seeded + 262 save/restore helpers). Raw C in raw/ (pipeline/any360.py fable2 decompile). Functions with VMX128 code
(sub_82276C30, sub_8226EA00, sub_82817748, sub_82C52A80) decompile with gaps: Ghidra has no Xenon extension here, so
the generated C++ is the reference for them.

## Fable's own code and libraries

- lhaudio (0x82C40000-0x82C70000): Lionhead's audio engine, from the strings its code refers to
  ("D:\dev\Fable2\GoldBranch\SourceCode\ctg\lhcomponents\lhaudio", "Limiter Enable", "Dither Enable"). It is
  Lionhead's shared engine code (lhcomponents: Fable III and other Lionhead titles would link it too), so it is
  ported in Any360 (layer/engines/lionhead/, keyed by engine and version) and bound here, never written in this port.
- 0x82CF6E00-0x82CF8E70: called only from lhaudio (sub_82CF8CA8 <- sub_82C52A80), scalar float, no system calls:
  likely the XDK's X3DAudio. A library, ported in Any360.
- sub_82B8D010 (bit-stream decoder, 16/16/4/8-bit fields): no match in any title (library_scan), treated as Fable's own.
- Libraries found in the profile, ported in Any360 by the libs-handler, never here: the pow variant sub_821FE378 and
  its helpers (CRT), the D3D query GetData inlined at sub_8220BE78, XAudio's mix and I3DL2 reverb, the XMA register
  writes.

## Occlusion results (src/frame_waits.cpp)

sub_8220BDD8 is rewritten natively from the decomp: an entry {word, query, object} answers "drawn" at once when the
word's top bit is set; otherwise GetData(query, &result, 16, 0) until S_OK, then bits 19-25 of the word get
passed * 100 / total (result +4 and +12) when total is not 0, and the answer is result +0 != 0. GetData stays the
called function (sub_8220BE78), so the libs-handler's D3D query native binds under it without a second symbol.
The game's loop retries at once (--fable2_query_wait=0); 1 yields, 2 sleeps on the GPU's progress (at most 1 ms), and
--fable2_wait_stats reports results a second, tries not ready and time waited. 2 is the default since the A/Bs of
2026-12-23 (docs/perf/README.md, Any360 0.1.1116): on 4 cores the three are the same (48 FPS, all z under 1); on 2 cores
(Radeon) the spin held 54% of the processor time, and 2 took the process from 138% to 81% of a core and the 1% low from
8.6 to 10.4 FPS (z -9.4, without the series' duplicated logs). On Any360 0.1.1143 the same holds: 2 against 0, CPU
77% against 155%, 1% low 12.2 against 9.6 FPS.

## Game loop idle (src/frame_waits.cpp)

sub_82276C30 (the fixed-step game loop) calls sub_82CBD098 (NtYieldExecution) at 0x82277208 while no tick is due.
--fable2_tick_sleep_us sleeps that many microseconds there instead (high-resolution waitable timer on Windows);
other callers of sub_82CBD098 keep its own code.

## Next hot functions of the Bowerstone profile (raw/batch-8219EC50-82B8C1C8.c)

Most of what sits in the game's address range is library code that the inventory's ranges miss. It goes to Any360:
- Lua 5.1.2 core, outside titles/fable2/modules.json's Lua range (0x82A1E620-0x82A38E58):
  - luaV_execute sub_822DE008 (recursive, 4.5 KB);
  - luaH_getstr-like sub_82228570 (walks a string's hash chain, tag 4);
  - luaH_get sub_822285D8 (tags 3/4, nil object 0x82099760);
  - luaV_gettable sub_822286D0 (the 100-step __index loop, "loop in gettable");
  - luaV_settable sub_82228830.
- C runtime (CRT): atan2 sub_8219EC50, sin/cos sub_82239F68, tan sub_82293CD0 (polynomials on tables at 0x832EEAxx).
- XAPI: QueryPerformanceCounter sub_8221EB58 (mftb; 5 s own across its calls).
- D3D: SetTexture inlined at sub_821B7020 (fetch constants at device + (stage + 0x30) * 0x18, dirty mask +0x18).
Fable's own code among the hot functions:
- the bit-stream decoder at 0x82B8xxxx: sub_82B8D010, sub_82B8C1C8 (its caller), sub_82B8BA00/BA70/BC08;
- sub_822AA628: the HDR luminance histogram (src/hdr_histogram.cpp), 1024 bins of a locked surface, then the shares,
  the cumulative shares and the luminances of three fractions; native behind --fable2_hdr_histogram, off until verified;
- sub_82284448: the search of an object's 8-byte entries by id (src/id_search.cpp), native by default;
- the game loop sub_82276C30 and the occlusion wait sub_8220BDD8.
