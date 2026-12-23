# Benchmark Lab | experimental local measurements

Single Windows x64 development workstation, RTX 4060 Laptop GPU, NVIDIA 610.78, Vulkan 1.4.341, Forward+, unoptimized SCU template_release. Local managed RelayEvolutionQA standalone, before the profiler label lifetime fix. Not a controlled product comparison. No Unity, Unreal or other engines measured. No remote or mobile data.

```powershell
$game = (Resolve-Path bin/RelayEvolution/Relay.console.exe).Path
& $game --rendering-method forward_plus --rendering-driver vulkan --resolution 1280x720 --audio-driver Dummy --disable-vsync --fixed-fps 60 --quit-after 220 -- --lab --profile-relay
# Append --cpu-lab after --profile-relay for the CPU path, keeping Vulkan identical.
```

Fresh process each time. Six runs in order below, fixed simulation delta, requested 1280x720 window, 4096 agents, no verification readbacks. F3 frame meter discards ten frames, samples 120 wall intervals, prints their nearest-rank p95 and the **last** viewport CPU/GPU counters at frame 130. No sleep pacing implied by fixed fps. CPU reference uses GDScript plane iteration and uploads full transforms. GPU uploads positions and runs a compute compaction. Both include managed simulation, rendering and UI overhead. Not isolated culling kernel times. Draw count 6 each, texture counter 76.8 MiB; video counter 111.0–111.3 MiB. These are engine counters, not total board memory.

| Path | Wall p95 ms | Last viewport CPU ms | Last viewport GPU ms |
|---|---:|---:|---:|
| GPU | 4.74 | 0.61 | 0.35 |
| CPU | 19.01 | 0.67 | 2.34 |
| CPU | 18.40 | 0.72 | 1.65 |
| GPU | 9.72 | 0.57 | 1.43 |
| GPU | 7.42 | 0.22 | 1.31 |
| CPU | 10.90 | 0.66 | 1.71 |

**Do not turn these samples into a general speed claim.** Other machine activity, thermal state, driver caching and frame-to-frame workload vary. Median run p95 was 7.42 ms GPU and 18.40 ms CPU. The primitive counter differs between indirect and direct submissions (about 53.8k vs 24.2k) and is not a reliable indirect visibility count. Instead `--verify-lab` checks the actual command count and every compacted position at three times against a CPU set. At the last check 1765 were visible. Separate movie captures at 960x540 matched pixel-for-pixel across the top 480 rows of frames 7, 10 and 11 (excluding the different HUD).

Next: larger sweeps, warm-cache policy and independent hardware, streamed world workloads, animated characters, audio, networking, VRAM residency and full profiler traces. No acceptance thresholds derived from these six runs.
