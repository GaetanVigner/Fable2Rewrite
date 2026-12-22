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
The game's loop retries at once; --fable2_query_wait 1 (yield) and 2 (sleep on the GPU's progress, at most 1 ms)
are the variants to A/B, with --fable2_wait_stats for results a second, tries not ready and time waited.

## Game loop idle (src/frame_waits.cpp)

sub_82276C30 (the fixed-step game loop) calls sub_82CBD098 (NtYieldExecution) at 0x82277208 while no tick is due.
--fable2_tick_sleep_us sleeps that many microseconds there instead (high-resolution waitable timer on Windows);
other callers of sub_82CBD098 keep its own code.
