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
