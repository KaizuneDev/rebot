# Rebot evolution | verified entry point

Branch `feature/production-tools`, HEAD `9ef05aa90a9e4e7c90580218dfda560ba7b9b5f3`. `git status --short --branch` was clean. Inspected commit paths, diffs and ancestry against `fcc86cea29`; 29 files changed, 1,488 insertions, 99 deletions. 14,568 tracked paths; 59 module configuration scripts. This is a tree inventory and targeted source review, not a claim to have validated every line, driver or port.

| Revision | Verified contents and limits |
| --- | --- |
| `9acff9641e` | Forward-only graph level pass, cache mkdir recheck. Palette header also moved here, but includes still used the old path. |
| `5d8951eb39` | Conditional zero SBT range for inline queries, mesh-based test, API doc. Not an RT lighting pipeline. |
| `3ec6a33bd2` | Corrected palette includes and implemented shared Modern colors, Italian entries and checksum-staged packages. Use this or later, not either preceding intermediate tree, for builds. |
| `5e112edc15` | Relay editor plugin adds a paged filesystem browser, multi-cue editing, timing and regression checks. Not global built-in docks. |
| `1dd1f78332` | F3 viewport meter, C# sight/hearing, two in-process ENet clients and export harness. |
| `9ef05aa90a` | Documentation and benchmarks; no code changes. |

## Build and functional evidence at entry

Windows x64 managed editor, VS 14.5 and Windows SDK 10.0.28000.0: incremental SCons build (Mono, Vulkan, OpenGL, SCU, no optimization, no D3D12/ANGLE/AccessKit) completed in 58.10 s. A disposable self-contained copy of the incoming editor ran the existing Relay verifier in an isolated project. `dotnet build` passed, as did 96-frame repeatability, cuts, audio start, cue lock/edit/save, Inspector undo/redo, native 2D floor/raycast/jump, managed sight/occlusion and two loopback replies. This is not an all-target clean build or full module test suite. Existing release template and standalone smoke outputs were present. See the build instructions for current verification commands and the status log for this run's additional checks.

## Boundaries and known limitations

- `RenderingServerDefault` feeds canvas and scene culling, clustered Forward+ and other renderer paths. RD records buffer, texture, compute, graphics, AS and timestamp dependencies and batches barriers. Vulkan already exposes indirect MultiMesh commands and hardware-query features. Previous diagnostics included an SPIR-V query warning; visual RT, controlled performance wins and cross-device coverage are not established.
- **No PhysX adapter or SDK found** in tracked filenames or registered modules. Jolt and GodotPhysics3D exist, alongside independent GodotPhysics2D. Earlier PhysX work is license/source research only. No PhysX parity or CUDA claim.
- Native AnimationMixer/Player/Tree and editor plugins provide clip, graph and rig tools. Relay handles an authored clip, two cameras and cue lists. Its single AudioStreamPlayer retriggers; AudioServer owns buses/effect chains. No sample-accurate multi-track authoring, independent DSP graph or video pipeline.
- MultiplayerAPI, scene replication and ENet exist. WebRTC interfaces are not evidence of a bundled native service, NAT traversal or remote authority tests. Relay's two clients share the process.
- EditorNode, EditorDock, EditorSettings, EditorInspector, EditorFileSystem and EditorResourcePreview are real shared infrastructure. Relay's browser filters in-memory metadata and resolves dependencies on selection; reverse indexing and hashing were absent. Hub transfer queue is not persisted, resumed or signed. Never auto-install staged content.
- Scripting is a managed Mono host with GodotSharp ABI, SDK source items, native extension points and preserved GDScript. Packaging four development NuGets is not a clean-room managed runtime. Windows is the only exercised target; Linux, macOS, mobile, Web and licensed consoles are unvalidated here.
