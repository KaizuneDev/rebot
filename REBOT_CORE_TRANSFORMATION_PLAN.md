# Core transformation | engineering decisions

Keep file formats, node identities and upstream service contracts until real migration tests exist. Existing names below are source boundaries, not new SDK packages. No optional feature becomes required merely to open a project.

| Boundary inspected | Decision and ownership | Migration gate |
| --- | --- | --- |
| `core/object`, ObjectDB, RefCounted, signals | Retain IDs and deferred calls. Use Ref for resources, not arbitrary Nodes; avoid managed delegates keeping scenes alive. | Test unsubscribe, scene change, freed targets and reload. |
| `scene/main`, SceneTree and main loop | Retain parent ownership, enter/ready order, fixed and idle groups, queued deletion. Scene APIs stay on the main thread. | Measure first; no forced global ECS or reordered callbacks. |
| `scene/resources/packed_scene`, ResourceLoader, UID and saver | Extend with adapters using paths/UIDs. Preserve ownership during instantiation and save. | Round-trip scenes, missing references, cancellation and import. |
| `core/object/worker_thread_pool`, synchronization | Reuse worker jobs; pass plain snapshots and merge results after completion. Avoid Node pointers and renderer calls in workers. | Bounded queues, stale-generation rejection and shutdown tests. |
| Runtime data lane | Add opt-in dense transforms/velocities, stable handles and explicit Node3D import/export. Batch render representations and throttle distant state instead of nesting thousands of scenes. | Interoperate with traditional scenes; reject stale handles. No claim of general archetype scheduler. |
| RenderingServer / RD / drivers | Extend rather than fork. Instrument the real final dependency order and barrier records. Use existing indirect buffers where supported; retain CPU/raster compatibility. | Capture validation and known-input output checks precede aliasing, pass culling or async queues. No forward-edge change without restoring topological validation. |
| 2D and 3D physics, navigation | Keep distinct server managers, query filters, shape RIDs and MT wrappers. Use the same authored geometry for collision/nav input, not an implicit sync between solvers. | Require body, query, callback, solver and lifetime parity before making another backend default. |
| Display, Input, UI | Retain native windows, actions and focus. Extend existing theme generator and command palette. | DPI, keyboard and accessibility matrix before removing legacy layouts. |
| Animation, audio and cinematics | Keep animation resources and mixer clocks. Separate pure frame sampling from event crossings; offline jobs must not mutate authoring scenes. | Timeline save/reload, deterministic frames, audio timing and export assertions. |
| Multiplayer / AI | Isolate agent data from presentation, transport from authority. Keep RPC policy and validation outside simulation. | Real packet replay, independent clients and loss tests before network guarantees. |
| Editor / assets / export | Keep editor-only tooling in tools builds or plugins, bridge via existing file and preview services. Never ship editor dependencies by default. | Fresh export, manifest verification, licensing and runtime smoke. |
| C# / GDScript | Extend opt-in managed sources without replacing native Object bindings. Bind shared functionality through existing generated APIs. Preserve script fallback. | API, lifecycle, deployment and package mapping tests; deprecations require a converter. |

Order: baseline → measured graph and server tests → data/scene and authoring adapters → sample-driven runtime and managed export → release evidence. Remove only proven duplicate implementation after compatibility tests. Full scene virtualization, a replacement solver, render aliasing and codec integrations remain separate projects, not implied by this plan.
