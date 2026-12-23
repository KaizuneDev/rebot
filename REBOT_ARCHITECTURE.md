# Rebot | baseline audit and design decisions

**Audit target**: [KaizuneDev/rebot](https://github.com/KaizuneDev/rebot) `master` at
`1d0a6fe97e8e19781f4915dafa6f745f795ce73e`. The advertised [Godot HEAD](https://github.com/godotengine/godot/commit/1d0a6fe97e8e19781f4915dafa6f745f795ce73e)
was identical at checkout. `version.py` reports Godot 4.9.0 dev. This is a moving development branch, **not** a stable release.

Scope: inventoried the entire tracked tree (14,500 paths, 88,751 reachable commits, 59 module configurations, 220 SCsub files), then inspected subsystem entry points, registrations, project lifecycle, build scripts and existing tests. Not a line-by-line source, security or licensing review. Reproduce the inventory with `git ls-tree -r --name-only 1d0a6fe97e` and `git rev-list --count 1d0a6fe97e`.

## What owns what

| Baseline | Keep and extend | Rebot boundary |
| --- | --- | --- |
| `main/main.cpp`, `core/` (476 files) | Startup registers core, servers, scenes and tools; ClassDB, ObjectID, Variant, ResourceLoader and ResourceSaver are shared contracts. | Avoid a parallel object system, project format or game loop. Register optional modules at their required initialization level. |
| `scene/` (852) | SceneTree processes fixed and idle phases, deferred operations and deletion. Nodes own child lifetime. Resources hold authored data. | Bind managed components and cinematic tracks to nodes, not editor views. Never mutate the live tree from a worker. |
| `modules/` (3,206) | `config.py`, `SCsub`, `register_types.cpp` separate build, registration and use. ScriptServer is the language boundary. | [Managed scripting](REBOT_CSHARP.md), [AI](REBOT_AI.md) and [multiplayer](REBOT_NETWORKING.md). New optional dependencies must fail closed when not built. |
| `servers/` (544), `drivers/` (240) | RIDs and backend interfaces isolate rendering, physics, audio and display. | [Rendering](REBOT_RENDERING.md), [physics](REBOT_PHYSICS.md) and [media](REBOT_AUDIO.md). Preserve fallback paths and keep device ownership with the server. |
| `editor/` (1,841) | EditorNode assembles EditorMainScreen, EditorDockManager and plugins. EditorFileSystem owns import scans, FileSystemDock browsing, EditorResourcePreview thumbnails and EditorInspector property editing. | [Studio](REBOT_STUDIO.md) coordinates real tools; [animation](REBOT_ANIMATION.md) splits authoring, state evaluation and sequencing. Undo/redo operates on documents, not widgets. |
| `platform/` (870) | `editor/export/` selects EditorExportPreset and EditorExportPlatform, runs plugins and uses platform templates. Managed publish has a separate export plugin. | Game export stays distinct from MovieWriter capture. Build and run matching managed templates per target before advertising support. |
| `tests/` (239), `doc/`, `misc/`, `.github/`, `thirdparty/` (4,909 vendor paths) | Native tests, shader fixtures, API XML, build tooling, CI and bundled libraries. | Add regression fixtures at feature boundaries. Preserve [notices](THIRD_PARTY_LICENSES.md); do not edit vendor code for branding. |

## Build contract

`SConstruct` checks Python 3.10+ and SCons 4.4+. Platform detection selects compiler, SDK and supported renderers. The Windows development check uses x64 MSVC, Vulkan and OpenGL, without optional ANGLE, AccessKit and D3D12 SDKs. The managed module is opt-in; its `global.json` requests SDK 10.0.100 with latest-major roll forward. The target framework is net10.0, not whatever SDK is newest. See [build and checks](REBOT_CSHARP.md).

## Compatibility policy

Keep upstream class names, `.godot` data, serialized resource types, script IDs, project keys, native bindings and export template identities stable. Add preferences only on project creation. Default absent keys to legacy behavior. Never auto-convert scripts or rewrite existing project files to enable features. Version new resources, validate missing bindings on load, provide a migration preview and make destructive edits explicit. Changes to engine versioning or assembly identity require a separate import/cache and package plan. Test native-only and managed builds separately. Track release evidence in [status](REBOT_DEVELOPMENT_STATUS.md).

## Production-tools evolution

[Entry audit](REBOT_ENGINE_CURRENT_STATE_AUDIT.md) and [ownership plan](REBOT_CORE_TRANSFORMATION_PLAN.md). Two additive native changes: debug RD graph serialization and an editor-only cached file dependency binding. The [managed population](REBOT_WORLD_PRODUCTION.md), editor docks and [offline sampler](REBOT_CINEMATICS.md) live in Relay. No SceneTree, export ABI or project format migration is required.
