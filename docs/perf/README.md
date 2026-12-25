# Performance results

## 2026-12-23: occlusion query wait (`fable2_query_wait`)

Build: Fable2Rewrite 5ea81b6 on Any360 0.1.1116. Lot G (4 processors, mask 0xF00), uncapped
(`--vsync=false --any360_gpu_vblank_hz=1000`), Bowerstone route timed on presented frames
(`--any360_input_frame_cap_ms=50`), walk measured from 230 to 320 s. 5 launches per variant, alternating.
The three launches that overlapped another suite on the machine (run2 qw=1, run2 qw=2, run3 defaults) were rerun
once at the end of the series in the same order; `runs.txt` lists the reruns.

| | defaults (0, spin) | 1 (yield) | 2 (WaitGpuProgress) |
|---|---|---|---|
| steady FPS, mean (median) | 47.9 (44.1) | 48.2 (44.7) | 48.1 (44.2) |
| 10% low | 41.3 | 41.5 | 41.2 |
| 1% low | 37.2 | 37.5 | 37.2 |
| dip 1% low | 26.1 | 27.3 | 26.9 |
| CPU, % of a core | 193 | 192 | 193 |
| GPU % | 26 | 26 | 26 |
| private memory | 2825 MB | 2822 MB | 2817 MB |

Rank test against defaults: every z under 1 in absolute value. The default stays 0.

One profiled launch per variant (60 s from 200 s): with 1, the query wait sub_8220BE78 falls from 916 to 332 ms of
own time and the frame rate does not change. The largest cost is Any360's host GPU path
(`VulkanRenderer::Copy` 15.5 s of 93 s of processor time; about 31 s with tiling, conversion and packet handling),
against 44.7 s for all title code.

Files: `2026-12-23-query-wait-frame_lows.txt` (tools/frame_lows.py), `-runs.txt`, `-profile-*.txt`,
`-logs.tar.xz` (every launch's log, the replaced ones under `perturbed/`).

## 2026-12-23: the same on 2 cores (lot R, Radeon, mask 0x5000)

Same build (5ea81b6 on Any360 0.1.1116), route and series, with a fourth variant `--any360_xdk_natives=false`. The mask
held in every launch. 5 of the 20 launches stayed on the main menu (the scripted A missed) and have no period in play:
run3 defaults, run3 natives off, run4 and run5 qw=1, run2 qw=2. 4 more are copies of the launch before them: when two
variants shared a build folder, the previous log was still held and the series script copied it again (natives off
runs 2 and 4, qw=1 run 1, qw=2 run 3; fixed in the script since, found by md5). The table counts the launches left:
4, 3, 2 and 3 (`-runs-dedup.txt`).

| | defaults (0, spin) | natives off | 1 (yield) | 2 (WaitGpuProgress) |
|---|---|---|---|---|
| steady FPS, mean (median) | 10.6 (10.5) | 10.6 (10.4) | 11.1 (10.9) | 10.9 (10.8) |
| 10% low | 9.7 | 9.6 | 10.8 | 10.6 |
| 1% low | 8.6 | 8.6 | 10.2 | 10.4 |
| CPU, % of a core | 138 | 142 | 137 | 81 |
| GPU % | 78 | 78 | 80 | 79 |
| private memory | 2756 MB | 2742 MB | 2751 MB | 2744 MB |

Rank test against defaults: natives off, FPS and lows every z under 1, CPU z -2.94 (the natives save a little).
qw=1: FPS z -3.80, 10% low z -7.46, 1% low z -7.29. qw=2: FPS z -2.32, 10% low z -7.66, 1% low z -9.39, CPU z +9.58.

On 2 cores the spin in the query wait is the largest cost: sub_8220BE78 holds 32.8 s of the 60.8 s of processor time
in the defaults profile. With 2 it leaves the profile and the process uses 0.56 cores instead of 1.01. The GPU is at
78-80%: on this machine the frame is GPU bound at about 11 FPS.

Files: `2026-12-23-lotR-frame_lows-dedup.txt` and `-runs-dedup.txt` (the counts above; `-frame_lows.txt` and `-runs.txt` are the first reading, copies included), `-profile-*.txt`, `-logs.tar.xz`.

## 2026-12-23: Any360 0.1.1143 against 0.1.1116, both with fable2_query_wait=2

Build d5a9a92 on Any360 0.1.1143 (G8: the GPU resolves' extents fixed; the shadow map at 12BE2000 stays on the GPU)
against 5ea81b6 on 0.1.1116 run with `--fable2_query_wait=2`. The route of `route/`, uncapped, 5 launches each,
alternating, every launch in play and every log unique (md5). z below is the rank test over the launches' means
(`launch_means.py`); with 5 against 5 the largest it can be is 2.61.

Lot G (4 processors, mask 0xF00, RTX 5070 Ti):

| | 0.1.1143 | 0.1.1116 |
|---|---|---|
| steady FPS, mean (median) | 102.1 (97.0) | 47.2 (43.1) |
| 10% low | 86.3 | 40.3 |
| 1% low | 64.7 | 34.6 |
| dip 1% low, slowest frame | 49.3 FPS, 25.2 ms | 23.6 FPS, 47.4 ms |
| frames over 16.7 ms in the dip period | 18.8 | 162.2 |
| CPU, % of a core | 213 | 196 |
| GPU % | 48 | 25 |
| private memory | 2814 MB | 2820 MB |

Every figure z +2.61 (the launches do not overlap). Profile (60 s from 200 s): `VulkanRenderer::Copy` (15.6 s on
0.1.1116) and `TiledOffset2D` are gone; the largest now are lhaudio sub_82C62548 8.8 s, driver time booked to
vkGetInstanceProcAddr 8.4 s, `VulkanRenderer::Draw` 5.6 s. The 70.5 FPS measured on 0.1.1129 had the shadow map
re-read every frame (3.75 ms) and is replaced by these.

Lot R (2 processors, mask 0x5000, Radeon iGPU):

| | 0.1.1143 | 0.1.1143 qw=0 (2 launches) | 0.1.1116 |
|---|---|---|---|
| steady FPS, mean (median) | 13.4 (13.2) | 12.7 (12.4) | 10.9 (10.8) |
| 10% low | 12.8 | 10.7 | 10.6 |
| 1% low | 12.2 | 9.6 | 10.2 |
| CPU, % of a core | 77 | 155 | 82 |
| GPU % | 93 | 89 | 79 |
| private memory | 2762 MB | 2754 MB | 2743 MB |

0.1.1143 against 0.1.1116: FPS, lows and GPU z +2.61, CPU z -1.36; about +20%, the iGPU now at 93% (GPU bound). Both run
over the input clock's 50 ms a frame, so each covered a slightly different stretch of the walk: not an exact figure.
qw=2 against qw=0 on 0.1.1143 (indicative, 2 launches of qw=0, 3 lost to the copied logs): lows z +1.94, CPU z -1.94.

Files: `2026-12-23-1143-lot{G,R}-*` (frame_lows, runs, profiles, logs).

The whole machine (16 processors, mask 0xFFFF, RTX 5070 Ti), 0.1.1143, 3 launches, nothing else running: steady FPS
112.7 (median 112.8), 10% low 98.7, 1% low 58.3; dip 1% low 41.6, slowest frame 31.0 ms; CPU 219% of a core (14% of
the machine), GPU 53%, private memory 2846 MB. Against lot G's 4 processors: about +10% FPS, the 1% low no better.
The process uses 2.2 cores and the GPU half: a serial path (game and render threads) sets the frame, not the
processor count or the GPU. Files: `2026-12-23-1143-full-*`.

## 2026-12-23: Lionhead's Huffman texture decoders in native code (F17, Any360 0.1.1160)

Build 97849be on Any360 0.1.1160, lot G, the same route, 5 launches each, alternating: the decoders bound
(`--any360_xdk_skip=none`, so both arms take the same route for the other bound functions) against
`--any360_xdk_skip=LionheadHuffmanDxt1Image,LionheadHuffmanAlphaImage`. The first launch with the decoders overlapped
another session's disk test while loading (it reached play 4.7 s late) and is replaced by a sixth.

| | decoders native | the game's own |
|---|---|---|
| steady FPS, mean (median) | 106.1 (99.3) | 104.4 (100.6) |
| 10% low | 90.7 | 88.2 |
| 1% low | 59.6 | 58.8 |
| dip 1% low, slowest frame | 45.1 FPS, 27.0 ms | 46.1 FPS, 31.0 ms |
| CPU, % of a core | 209 | 211 |
| GPU % | 50 | 49 |
| private memory | 2802 MB | 2815 MB |

Launch means: FPS z +0.52, 10% low z +0.94, 1% low z +1.15, CPU z -0.52: the same within the launches' spread, no
low worse. The decoders run on their own thread, at most about 4% of a core in play. Verify (one launch, 360 s):
8292 calls, 0 different; the native declines 0.3-0.6% of the DXT1 images, mostly while loading.
Files: `2026-12-23-f17-*`.

## 2026-12-24: verify on Any360 0.1.1204 (noise shaping, id search, HDR histogram)

One untimed launch on lot G, 300 s, the route, `--any360_xdk_verify=true --fable2_hdr_histogram_verify=true
--fable2_id_search_verify=true`:

| | calls | verified | different |
|---|---|---|---|
| LionheadNoiseShapeBlock (82C60180) | 35615 | 35615 | 0 |
| LionheadHuffmanDxt1Image | 1547 | 1537 | 0 (10 declined) |
| LionheadHuffmanAlphaImage | 4158 | 4157 | 0 (1 declined) |
| id search (82284448, src/id_search.cpp) | 22820702 | 22820702 | 0 |
| HDR histogram (822AA628, src/hdr_histogram.cpp) | 5701 | 5701 | 1 |

The id search is on by default. The histogram's one difference (bin 0: 361 against 341) came from a verify that ran
the native, then the game's code, on a surface the GPU writes; it stays off until the verify that runs the game's
code before and after the native gives 0. Its time: 0.055 ms a call native against 0.297 ms. A diagnostic profile
on the same build (60 s from 200 s): 1.51 cores against 1.68 on 0.1.1143; Lionhead's audio filter 1.8 s against
10.2 s; the largest now are the driver (8.7 s) and `VulkanRenderer::Draw` (6.4 s).

## 2026-12-24: HDR histogram verify (game, native, game) and the game loop's tick wait

Build out/build-1204 at 7f39d8a, Any360 0.1.1204, untimed minimized launches of 300 s on the route.

HDR histogram (822AA628), `--fable2_hdr_histogram_verify=true` on lot G: 5581 calls, 5581 verified, 0 different; in
1 call the game's two runs differed (the GPU writes the luminance surface during the call, a race the game's own
code reads too; it explains the one difference of the first verify). 7.8 ms native against 53 ms the game's in
each 5 s (6.8x). Now on by default.

Game loop tick wait (`--fable2_tick_wait`, src/frame_waits.cpp): one launch each way on each lot,
`--fable2_wait_stats=true` in both; play window from 200 s (10 periods of 5 s):

| | FPS | 10% low | 1% low | CPU (% of a core) | yields a second | a tick's start after its time | over 1 ms | ticks late |
|---|---|---|---|---|---|---|---|---|
| lot R, off | 13.2 | 12.8 | 11.3 | 102 | 1414689 | 0.243 ms | 87 | 3 |
| lot R, on | 13.2 | 12.5 | 11.1 | 60 | 114838 | 0.150 ms | 103 | 2 |
| lot G, off | 30.0 | 29.2 | 27.8 | 140 | 1277894 | 0.343 ms | 122 | 0 |
| lot G, on | 30.0 | 29.2 | 28.0 | 89 | 119831 | 0.078 ms | 50 | 3 |

These launches had vsync on and the 60 Hz vblank (the A/Bs pass `--vsync=false --any360_gpu_vblank_hz=1000`): the
game presents every second vblank, so lot G sat at its 30 FPS cap and measured CPU only; lot R, GPU-bound at about
64 ms a frame (draws about 50 ms), is under the cap. The loop ran 30 ticks a second in all four, one tick between two waits but for 6 to 9 in each whole run. On, it
sleeps 30 times a second, about 800 ms a second, and about half a core less is spent; ticks start later than due
by less on average. One launch each, untimed: a trend. It stays off until a timed A/B shows the lows unchanged.
Logs: F:/Crackdown/scratch/port-fable-2/tick-{R,G}-{off,on}.log, verify-hdr.log.

Frames above 30 a second (2026-12-24, one untimed launch on lot G, uncapped: `--vsync=false
--any360_gpu_vblank_hz=1000`, `--fable2_frame_stats=true`, play window from 200 s): Any360 counted 80 to 150 FPS
while the render thread took a new frame from the game loop's ring 30.0 times a second and the same one again 0
times (the counter at 822943E8, lr 0x822E065C). So the render thread draws several presents for each frame of the
game loop without taking the ring again. A burst of 12 consecutive presents at 250 s (Any360's `.burst`) has 12
different images: the camera moves on every one, the mean pixel difference between neighbours falls from 33 to 12
as the camera eases. The frames above 30 are drawn with a new camera, not repeated. At 60 Hz with vsync the game's
own two-vblank wait holds it at 30. Log: F:/Crackdown/scratch/port-fable-2/frames-G.log, burst-sheet.png.

Game loop tick wait, timed A/B (2026-12-24 08:30-09:30, lot R, 5+5 alternating launches of 360 s, the 03:22 build
copied to out/build-1204-tick, `--fable2_wait_stats=true` in both, builds paused):

| | FPS | 10% low | 1% low | dips 1% low | CPU (% of a core) | GPU % | a tick's start after its time | over 1 ms a launch | the most |
|---|---|---|---|---|---|---|---|---|---|
| off | 13.6 | 13.0 | 11.4 | 9.9 | 103 | 94 | 0.38 ms | 153-238 | 10.8-29.3 ms |
| on | 13.6 | 13.0 | 11.5 | 10.1 | 61 | 94 | 0.24 ms | 83-94 | 29.4-31.8 ms |

Launch-means z (5 against 5, at most 2.61): FPS -0.12, 10% low +0.42, 1% low -0.58, dips 1% low -1.67, slowest
frame +0.10: no difference in frames. CPU 42 points of a core less. Ticks start late by less on average and half as
often by over 1 ms, but every launch on has one tick about 30 ms late (off: 11 to 29 ms), not yet explained.
Logs: F:/Crackdown/scratch/port-fable-2/ab-20261224-0830-R.

Present interval (`--fable2_present_interval`, src/present_interval.cpp; 2026-12-24, Any360 0.1.1242, lot G, 60 Hz
with vsync, one untimed launch each, play window from 200 s, `--fable2_frame_stats=true --fable2_wait_stats=true`):

| interval | FPS | 10% low | 1% low (lowest period) | slowest frame | CPU (% of a core) |
|---|---|---|---|---|---|
| 0 (the game's: 2 vblanks, logged as 0x2) | 30.0 | 29.3 | 24.5 (20.9) | 53.7 ms | 117 |
| 1 | 60.0 | 56.4 | 36.4 (30.0) | 55.9 ms | 155 |

The game loop runs 30 ticks a second in both and the render thread takes 30 new frames a second; at interval 1 the
other 30 are drawn with a new camera. A burst of 12 consecutive presents at 250 s: all differ, the mean difference
between neighbours 13-16 and even (the child walking). The input replay steps on the title's presented frames, so at
60 FPS it plays the route twice as fast against the game's ticks: the shots match at 215 s and part after; this
route cannot compare the two intervals in a timed A/B. Logs: F:/Crackdown/scratch/port-fable-2/interval-{0,1}.log,
iv0/, iv1/, burst-sheet-iv1.png, iv-compare.png.

Interval check (2026-12-24, 0.1.1242 + 2091707, lot G, 60 Hz vsync, untimed, `--fable2_input_stats=true`): interval
2 twice, interval 1 once. Controller reads (sub_822B2D60, the game's one XamInputGetState call) are the same in all
three: one host thread, 60 a second, from 822B3890 30.0 a second (once per tick) and from 822B3718 and 822BA4C8 15.0
each, at interval 2 as at 1. Input is read on the game loop's ticks, not per drawn frame. The shots do not decide
anything: launch-b.ps1 waits 3 s after each shot, so shots asked a second apart are taken seconds apart, and the two
interval 2 launches already part from each other by the second shot (mean difference 57 of 255, as against
interval 1). Whether the render thread eases the camera on elapsed time or by a fixed step a frame stays open: it
needs the camera's angle logged. Logs: F:/Crackdown/scratch/port-fable-2/interval-{0-a,0-b,1-a}.log, iv-compare3.png.

D3dBufferAppend 82B93150 proven (2026-12-24): D3D self-test, case FableBufferAppend (src/d3d_cases.cpp), 3000 calls,
0 declined, 0 different, median 21.3 ns original against 11.3 ns native (1.89x). Build fable2-1299b (Any360 0.1.1306,
lot G, slice 100 ms); the self-test was started by a test-only trigger on BlendEnable 821DC600 (local branch
selftest/fable2-1299-trigger, never pushed, dropped after the run) until Any360's landing 3 starts it from the D3D
state setters. Log: F:/Crackdown/scratch/port-fable-2/selftest-1299.log.

Render time at interval 1 (2026-12-24, fable2-1299b, lot G, 60 Hz vsync, untimed, `--fable2_present_interval=1
--fable2_render_time_stats=true`): the time the frames are drawn for (sub_821C38C8's f1) moves 1.000 s a second, at 60
frames a second, so it follows the clock and not a fixed step a frame. But in play (from about 145 s) every 5 s period
holds a frame drawn for an earlier time than the frame before it (steps down to -26 ms) and steps of exactly 33.33 ms,
one tick: the render time is held back to the game's ticks, then jumps. In the intro's 30-frame part the steps stay
between 16 and 51 ms. At interval 2 on lot R (same build) the steps stay between 11 and 55 ms in play. Interval 1 is
not correct as it is: frames out of time order. Logs: F:/Crackdown/scratch/port-fable-2/tick-G-off-iv1.log,
tick-R-on-1299.log (the latter shared the Radeon with GTA IV at its end; its render steps before 16:56:47 are used).

The game's own interval 1 (2026-12-24, fable2-gi = Any360 0.1.1311 + efde2ff, lot G, 60 Hz vsync, untimed,
`--fable2_game_interval=1 --fable2_render_time_stats=true`): the game made its device with interval 1 itself ("the
game's presentation interval is now 0x1"), 60.0 FPS, median 16.5-16.6 ms, 10% low 56.1-56.8, 1% low 32.0-37.6. Frames
drawn for an earlier time than the frame before: 2 in 300 s (counter run: one at a scene change, step -1 ms, as at
interval 2; one at -5 ms) and 2 in 280 s (shots run), against at least one in every 5 s period with the device-only
switch (steps to -26 ms). Steps of exactly one tick: 0 in most 5 s periods, 1-4 in the others. A burst of 12 presents
at about 250 s during a camera pan: 12 different pictures, neighbour differences 0.9-2.3 of 255. The default stays the
game's own (2) until the owner has looked. Logs and shots: F:/Crackdown/scratch/port-fable-2/gi-counter.log,
gi-shots.log, gi-shots/.

Tick wait, host yield against the guest's NtYieldExecution (2026-12-24, Any360 0.1.1325 with landing 2's pacer fix,
lot R, timed, all lots paused, 360 s a launch, alternating, no shots; launches 2-6 a side, pair 1 redone because
another session loaded the CPU during it): guest yield FPS 13.6 (median 13.1), 10% low 12.9, 1% low 10.9; host yield
13.6 (median 13.3), 12.9, 10.8. Rank test, guest against host: steady -0.44, 10% low -0.61, 1% low +0.75, slowest
frame in dips +1.98. Pacer sleeps that ended at a wait's end: 83 of 1576 (5.3%) and 68 of 1227 (5.5%), against 38 of
106 before the fix. Tick sleeps over 5-20 ms: 866 and 825; over 20 ms: 17 and 36. No difference, so
`--fable2_tick_host_yield` now defaults to false (the guest's own yield); the flag stays for comparison.
Both sides ran on the fixed version, so this shows the two paths equal, not what the fix gained in FPS over the version
before it; the gain shown is the pacer's own count (36% of its sleeps ended at a wait's end before, 5% now on both
paths). Overruns over 20 ms, 17 against 36, are too few to judge; kept in case they come back. The flag goes once a
later version confirms it.

Slow frames on the Radeon in play (2026-12-24, Any360 0.1.1325, lot R, untimed, `--any360_slow_frames=true` with the
A/B's flags, input script and route replay; without `--any360_input_script` and `--any360_input_replay` the game stays
on its title loop and never loads Bowerstone, so every run needs them): 12-15 FPS. Every frame takes about 74 ms on the
card (draws 55-60, resolves 4.8, other 3.9, texture copies 2.3, layer copies 2.0, depth resolves 0.8), and a frame
takes 76 ms on average, so the card sets the pace. The 120 slowest frames (94 ms on average, 114 at most) are 18 ms
over the others: 89 waited for the card at a memexport (83 ms on average, the CPU waiting for the frame before to
finish on the card), 23 had a spike in the renderer's own work (up to 38 ms). Cutting the memexport waits alone can
win at most the overlap of the CPU's 10 ms with the card's 74; the draws are the cost.

Lionhead dynamics, verify (2026-12-24, Any360 0.1.1325 + the profile edges, lot G, Bowerstone route,
`--any360_xdk_verify=true`, 300 s): LionheadEnvelope (82C613D0) 1,074,310 calls, 0 declined, 0 different, always 6
channels, calls of 2 to 18 samples (18 the most); LionheadClamp (82C5F2D8) 35,547 calls, 0 declined, 0 different, 6
channels x 256 samples. Both bound on main.

Host clock (same build, lot G, untimed, the counters on): `--fable2_host_clock` with `--fable2_game_interval=1`: 60.0
FPS in play, median 16.6 ms, 10% low 57.0-57.5, 1% low 35.4-38.1; render time 1.000 s a second in play; 1 frame drawn
for an earlier time (the scene change, as without it), 7 one-tick steps, all in the game's 30 FPS intro. With
`--fable2_game_immediate` as well, x2 render scale and MSAA 4x (profiler on from 200 s): 320-757 FPS in the menus,
52-96 in play (median 11.8 ms, 84.6 FPS, at the end), render time 1.000 s a second, the game loop at 30 ticks a second,
1 frame for an earlier time, 4 one-tick steps. The game's frame time follows real time above 60 with the host clock;
without it, at immediate, every present would add 1/60 s.

## 2026-12-25: uncapped by default (`fable2_host_clock`, `fable2_game_immediate`)

Fable II renders uncapped by default: both switches are on. The figures above that do not name them were taken at the
game's own interval (2) on its own clock; `--fable2_host_clock=false --fable2_game_immediate=false` reproduces them.
`--fable2_game_interval=1` to 3 wins over the immediate default and presents at that interval. Checked on lot G only (the
Radeon lot R not yet).

Check of the defaults (Any360 0.1.1326, lot G, x2 render scale, MSAA 4x, `--any360_gpu_vblank_hz=1000`, input set S,
lane AB, 240-360 s a run): in play 50-93 FPS, 1% low 22-42, render time 1.000 s a second, 1 frame for an earlier time
(the scene change), nothing held at 60; one stretch at exactly 30.0 FPS is the game's own pacing in that scene, with or
without the switches. Isolation runs: build-dyn with both off and with both on, build-unc with both off, with both
passed and with the defaults alone, all 30.0 new game frames a second.

The late game loop of some launches (about 1 in 4), fixed 2026-12-25 (Fable2Rewrite 27cf7a5). The render thread
(sub_8236C520 -> sub_822E0508) draws for the game's frame time (sub_82B69FA0) less a delay, and reads the game's updates
from the command ring that sub_8222AC38 fills only up to that time; the updates are stamped from the title's time base
((count - origin) / rate, 83496EC0 / 83496EC8; sub_82B89960 makes the game's clock on the same axis). The host clock
anchored at the game's first read and moved forward again only when the game's value fell a second behind it: when that
first read came early in loading, the clock stayed seconds behind the stamps for the whole run, the render thread read
the updates late, the ring stayed full, the game thread yielded for room (sub_8222AC38, runs up to 1.7 s), the loading
screen ran on at about 320 FPS and play started late. Not Any360's lock or its pacer: the device and section 834A5CE0
were free in every long wait. Proven by forcing it (`--fable2_host_clock_test_lag_ms=4000`, off by default: bad on the
old clock, loads normally on the fixed one). The clock is now held to the time base, forward only
(`src/host_clock.h`, unit test `tests/host_clock_test.cpp`: 8 of 8, 4 fail without the hold). Asked time minus time
base: -0.117 s with the fix, -0.115 to -0.140 s with both switches off (the game's own clock), 0.95 to 4.9 s behind
before. 2 + 2 on lot G (Any360 0.1.1404, 150 s, PC freezes present): the same FPS and lows, about 315 FPS on the loading
screen and 30 FPS (10% low 28, 1% low 18-23) in the opening scene, before and after.

## 2026-12-25: tick wait (`fable2_tick_wait`) 2+2 on the small machine row: stays off (closed)

Build out/build-fix (c4888e0 on Any360 0.1.1413), the same exe both sides, lot R (2 processors, mask 0x5000, Radeon iGPU),
x2 + MSAA 4x, `--vsync=false --any360_gpu_vblank_hz=1000 --fable2_wait_stats=true`, input set S, 330 s each, in the order
off, on, off, on. Play window 150-330 s. Logs, parser and script: `2026-12-25-tick-wait-lotR-logs.tar.xz`,
`2026-12-25-tick-wait-lotR-runs.txt`.

| | off1 | on2 | off3 | on4 |
|---|---|---|---|---|
| free RAM at start | 12.1 GB | 11.3 GB | 11.2 GB | 11.6 GB |
| FPS | 4.9 | 4.1 | 4.5 | 4.0 |
| 10% low | 4.2 | 3.9 | 4.2 | 3.8 |
| 1% low (PC freezes present) | 2.9 | 3.3 | 3.6 | 3.2 |
| CPU, % of a core | 76 | 39 | 71 | 42 |
| idle back-off slept | 87 s | 0.2 s | 85 s | 0.2 s |
| a tick's start after its time, mean / most | 1.32 / 63 ms | 1.58 / 60 ms | 1.09 / 56 ms | 2.09 / 66 ms |
| ticks over 1 ms late / over 20 ms | 687 / 26 | 394 / 0 | 694 / 18 | 267 / 0 |
| two or more ticks between two waits | 56 | 82 | 47 | 76 |
| iGPU | 96% | 97% | 97% | 97% |

On: about -12% frame rate in both pairs, CPU halved (mostly the idle back-off's sleep it replaces), no tick over 20 ms
late but a higher mean and more double ticks. Decision (fn-handler and the Ports handler, 2026-12-25): it stays off by
default and the question is closed; do not measure it again without a new form of the wait.

Indicative only: the iGPU was GPU-bound at about 4 FPS at x2 + MSAA 4x (the input clock's 50 ms cap means each launch
covered less of the walk), and the window was minimised, so 0 frames were presented on every launch. No ram-guard line
and no bad state (3 places of 82CA3430) in any launch.
