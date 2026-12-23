# Rebot | delivery order

[Baseline](REBOT_ARCHITECTURE.md) · [Evidence](REBOT_DEVELOPMENT_STATUS.md) · [Changes](REBOT_CHANGELOG.md)

Each row is a **target**, not a shipped feature. Dependencies are minimum inputs, not a requirement to finish unrelated work before trying a vertical slice. First priority: a real C# script in a running scene without disturbing an imported project. Second: one editable clip driving a deterministic shot and sound, not a nonfunctional studio mockup.

| Phase | Needs | Smallest useful delivery and acceptance check | Measure |
| --- | --- | --- | --- |
| 1 Audit | pinned fork | Identify upstream, compile desktop editor, generate bindings, run baseline fixtures and a managed scene. | clean vs incremental build time |
| 2 Identity/editor | 1 | New-project policy, original scalable icon family and reversible dock presets. Reopen an existing layout without changes. | launch and restore time |
| 3 Managed | 1, 2 policy | C# first choice with explicit override; generate, attach, disable, re-enable and free a component. Then Inspector aliases, export/debug and migration preview. | allocations and frame cost per active script |
| 4 Physics | 1, 3 test seam | Optional CPU PhysX server; compare queries, layers, triggers, joints and character behavior before changing any default. | step p95, memory, query throughput |
| 5 Animation | 2, 3 | Clip edit/undo and two-state blend with a live parameter trace. Verify seek and root motion. | evaluation time per rig |
| 6 Timeline | 5 | Two shots, a cut, keyed motion, a cue and an offline frame range. Scrubbing must not double-fire events. | seek latency and frame drift |
| 7 Rendering | 1, 6 reference scene | Profile raster, gate a single optional RT effect and compare disabled/unsupported output. | GPU timestamps and peak VRAM |
| 8 Native 2D | 5, 6, 7 counters | Rig and sprite exposures with onion skin, canvas lighting and sound. Verify native physics and PNG output without 3D. | canvas batches and frame time |
| 9 VFX | 6, 7 | Compile a typed spawn/update/output graph, seek a seeded effect, reject cycles. | compile time, particle GPU time |
| 10 AI/ML | 3, physics queries | Sight-to-blackboard decision, then bounded external training bridge and a Python-free inference fixture. | sensor cost, steps/s, inference latency |
| 11 Multiplayer | 3 | Host/client spawn and reconnect over ENet, then bundled native WebRTC interop with a browser via relay. | packet size, RTT and loss recovery |
| 12 Media/audio | 6 | Capability probe, subtitle and dialogue seek against a cut. Check software decode and absent codec fallback. | A/V skew, callback overruns |
| 13 Assets/export | 2, 6, 12 | Reimport a moved source by UID, validate dependencies, queue restartable image/audio renders and test exported games. | reimport time, frames/s |
| 14 Studio | 5–9, 12, 13 | Open, edit and render short 2D and 3D productions; play the same sequences in a game. | preview latency, render consistency |
| 15 Release | all above | Native/managed platform matrix, upgrade and rollback fixtures, long runs, signed artifacts and license review. | CPU/GPU p50/p95, memory slopes, crash counts |

For **every** phase: write contracts and failure modes first; keep implementation and tests in reviewable commits on a feature branch. Compile affected targets, run negative and compatibility tests, capture measurements with hardware/configuration and input size, update guides and limitations. Block merging on regressions. “Tested” must name its scope; production readiness requires distribution, performance and platform evidence, not a successful local build.
