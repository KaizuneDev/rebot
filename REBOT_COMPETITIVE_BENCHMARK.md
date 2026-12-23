# Rebot production tools | comparative baseline

**Windows x64 development build, not a release certification.** Reference columns describe documented workflows, not versions tested here. No competitor binaries were benchmarked. The only measured comparison is between Rebot revisions on this PC; a performance ranking would be unjustified.

## Workflow comparison

| Area | Rebot observation | Reference workflow | Concrete gap or next experiment |
| --- | --- | --- | --- |
| Rendering | RenderingDevice, Forward+, raster default, isolated inline ray queries | Unity URP/HDRP quality paths; Unreal Lumen; O3DE Atom frame graph | Evaluate a bounded ray-shadow pass on scene geometry, animation refits, history rejection and denoising. No RT visual effect is enabled today. |
| Physics | Native 2D, existing 3D server; Relay floor, jump and occlusion queries | Unreal Chaos; O3DE PhysX Gem | Backend parity matrix for shape lifetimes, queries, layers, contact ordering, editor debug shapes and fallback before a default switch |
| Animation and film | AnimationPlayer/Tree, Relay dock, deterministic motion, cuts and forward cues | Unity Timeline, Unreal Sequencer | Reusable resource clips, nested sequences, track grouping, shot blending, offline audio clock |
| Audio | AudioServer, native buses and effects, actual cue offsets | Unity AudioMixer; Unreal MetaSounds | Sample-clock queue and graph evaluation with a bounded realtime allocation budget |
| Assets / editor | Native filesystem + previewer, project-scoped paged asset dock; Hub and editor share presets | Unity Addressables, Unreal Asset Manager, O3DE Asset Processor | Persist reverse dependencies, batch invalidation, measure rebuild time on large trees, visual migration across workspaces |
| Profiling | Existing editor profilers and new F3 Relay overlay | Unity Profiler, Unreal Insights, Atom diagnostics | Match CPU/GPU frame IDs, export per-pass captures and repeat runs on controlled drivers |
| Networking | ENet server plus two local clients, no relay infrastructure | O3DE multiplayer; Unreal replication | Separate processes and remote networks, authority, loss, reconnect, WebRTC signaling / TURN |
| Scripting / export | Rebot managed SDK over GodotSharp, GDScript compatibility and real Windows player | Unity C# build profiles; Unreal C++ / Blueprints and cooking | SDK clean installs, cross-host builds, package verification, regression fixtures for reload |

## Local evidence

- Windows x64, RTX 4060 Laptop GPU, driver 610.78, Vulkan 1.4.341 reported by Rebot; Forward+ forced by CLI. Unoptimized local SCons build. The ordinary sample still defaults to GL Compatibility.
- Render graph: replace indegree count, stack order and separate level walk with one forward level propagation. Every adjacent edge points from an earlier recorded command to a later one; debug builds assert this where edges are added. Sorting by level, priority and original index and buffer/image barrier generation are unchanged. Revisit this invariant **before** introducing backward edges. No speedup claim.
- Before/after: fixed 24 fps, 960 by 540, first 18 Relay frames recorded with the movie writer in the editor. All 18 decoded images matched byte for byte (maximum channel delta zero). This is not full-sequence or device coverage. CPU render means reported during movie export were 56.78 and 165.45 ms respectively; the second run overlapped another GPU workload and triggered a shared cache creation race. These measurements are not equivalent workloads. The cache now retries directory access after a concurrent mkdir. Rebenchmark separately with warm caches, fixed power settings and no concurrent work.
- Inline query test: 12,672 expanded vertices from the actual Relay star, one BLAS, four TLAS builds with alternating instance translations, eight expected hits/misses verified by compute readback on a **local** RD. The backend advertised query support. A shader-tool diagnostic (`OpTypeRayQueryKHR is not supported yet.`) was observed despite correct outputs; investigate toolchain compatibility before enabling it outside tests. No RT pipeline shader, denoiser, refit or scene-wide acceleration structure was verified.
- Separate exported Windows player with `--rendering-method forward_plus --rendering-driver vulkan --resolution 1280x720 --audio-driver Dummy -- --profile-relay`: 120 wall intervals after ten warmup frames, p95 **9.90 ms**. Last sample: viewport CPU **0.64 ms**, GPU **0.28 ms**, physics **0.09 ms**, **14 draws**, **84,476 primitives**, video **140.1 MiB**, textures **108.7 MiB**, draw pipeline compilations **0**. Counters have different scopes; do not sum them or equate them to end-to-end latency. No discrete minimum VRAM or driver version is established.

## External technology gates

- PhysX **5.7.0**: upstream tag `109.0-omni-and-physx-5.7.0`, commit `176bc52d9605cedf79a5631ca42a42716f5f6d9d`. Checked the [version macros](https://github.com/NVIDIA-Omniverse/PhysX/blob/176bc52d9605cedf79a5631ca42a42716f5f6d9d/physx/include/foundation/PxPhysicsVersion.h), PxPhysics/PxScene headers and [BSD-3-Clause license](https://github.com/NVIDIA-Omniverse/PhysX/blob/176bc52d9605cedf79a5631ca42a42716f5f6d9d/LICENSE.md). No SDK, CUDA artifacts or binaries were imported. Verify build inputs, GPU component terms, driver and platform support separately. The 3D backend and 2D path are unchanged.
- [NRD license](https://github.com/NVIDIA-RTX/NRD/blob/master/LICENSE.txt) is an NVIDIA RTX SDK license, not the PhysX license. Do not ship it by inference. DLSS, XeSS, NRD and GPU PhysX are not added. Existing upscaling paths were not certified. Prefer a non-RT baseline until hardware feature checks, motion vectors and history behavior are validated on a second GPU.

## Public references

[Unity 6 manual](https://docs.unity3d.com/6000.0/Documentation/Manual/index.html) · [Unreal engine systems and workflows](https://dev.epicgames.com/documentation/unreal-engine/unreal-engines-systems-and-workflows-overview-for-unity-developers) · [O3DE frame scheduler](https://docs.o3de.org/docs/atom-guide/dev-guide/rhi/frame-scheduler/) · [O3DE Gems](https://docs.o3de.org/docs/user-guide/gems/reference/) · [O3DE multiplayer](https://docs.o3de.org/docs/user-guide/networking/multiplayer/) · [Godot feature list](https://docs.godotengine.org/en/stable/about/list_of_features.html)
