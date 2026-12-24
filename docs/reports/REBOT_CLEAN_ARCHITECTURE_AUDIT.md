# REBOT clean-architecture audit

Source revision audited: `c43207308ddefee429cc2a39ae682c91784958fd` (branch `feature/production-tools`), working tree of 2026-12-24.
Method: `git diff --name-status master...HEAD` against the unchanged upstream base `master` (`1d0a6fe97e8e19781f4915dafa6f745f795ce73e`), line counts with `Get-Content | Measure-Object -Line`, and reading of the subsystems named below. Numbers are measured on this checkout; nothing in this file is a plan presented as a result.

## 1. What the repository is

REBOT is a fork of the Godot 4.9 development branch. Relative to `master`, this branch adds 29 example files, 25 module files, 11 scripts, 8 tests, 6 editor files, 2 scene files, 2 workflow files and 60 Markdown/JSON reports, and modifies 24 editor, 24 module, 3 platform, 3 server, 3 script, 3 documentation, 2 `main/` files plus `version.py`, `README.md` and one scene file. The REBOT-authored native code outside tests is about 2,900 lines (PhysX server 1,335 lines in `modules/godot_physics_3d/physx/`, project hub 842 lines in `editor/project_manager/`, GameObject3D 128 lines in `scene/3d/`, component inspector 79 lines in `editor/inspector/`, managed components 180 lines in the SDK). Inherited code measured at this revision: `core/` 174k lines, `scene/` 282k, `editor/` 1.37M (generated icon and documentation headers included), `servers/` 180k, `drivers/` 87k, `platform/` 98k, `modules/` 307k, `thirdparty/` 1.61M.

Consequence for the directive: REBOT cannot truthfully be described as an engine with its own Core, object model, renderer or editor today. Every statement below classifies an inherited subsystem on evidence; "REPLACE" never means "already replaced".

## 2. Subsystem classification

Statuses: KEEP (sound, used as is), REFACTOR (kept, REBOT API layered on it), REPLACE (REBOT-native implementation justified, not done), ADAPTER (kept only for migration), REMOVE (obsolete). The "Evidence" column names the code that was read.

| Subsystem | Inherited implementation | REBOT state at this revision | Decision | Evidence and reasoning |
|---|---|---|---|---|
| Object, RefCounted, ObjectDB | `core/object/object.h`, `ref_counted.h`, `object_id.h` | Unchanged | KEEP | Instance ids, weak references through `ObjectDB::get_instance`, reference counting and the property/method dispatch already provide identity, ownership and safe references. A second base object would duplicate 174k lines of Core users. Open decision D01 in `REBOT_ARCHITECTURE_QUESTIONS.md` (specialize vs. replace) stays unanswered by the owner. |
| ClassDB, Variant, StringName, Callable, Signal | `core/object/class_db.*`, `core/variant/` | Unchanged; used by `GameObject3D` and `PhysXLink3D` bindings | KEEP | This is the reflection, serialization and scripting bridge that C# glue generation (`modules/mono/editor/bindings_generator.cpp`), GDScript and the Inspector consume. Replacing it means replacing every binding; no measured defect justifies that. |
| Resource, ResourceLoader/Saver, ResourceUID | `core/io/resource*.cpp`, `scene/resources/resource_format_text.cpp` | Unchanged | REFACTOR | Stable asset ids already exist (`uid://`). The audit found one reproducibility defect in the text format path (node `unique_id` assignment on repack, section 4) fixed by authoring data, not by changing the format. An AssetDatabase facade over `ResourceUID` + `EditorFileSystem` is the recommended route (decision D09). |
| SceneTree, MainLoop | `scene/main/scene_tree.cpp`, `core/os/main_loop.h` | Unchanged | KEEP (internal) | The directive's "World / Scene Runtime" is a naming layer; the tree already owns lifecycle, groups, process ordering and physics interpolation. Exposing it under a `rebot::` name without behavior change would be a rename, which the directive forbids. |
| Node, Node2D, Node3D | `scene/main/node.cpp` (22.6k lines in `scene/main/`) | `GameObject3D : Node3D` added as an opt-in specialization with components as owned children (`scene/3d/game_object_3d.cpp`) | REFACTOR | Measured in `modules/mono/tests/rebot/game_object.gd`: 2,048 entities built in 9.9 ms, five save/load cycles byte-stable, activation and ownership rules enforced. The Node graph remains the implementation detail; the user-facing default is still Node (decision D02 not approved). |
| PhysicsServer3D | `servers/physics_3d/`, `modules/godot_physics_3d/`, `modules/jolt_physics/` | `RebotPhysXServer` (PhysX 5.7.0, CPU) as a third selectable server; links `PhysXLink3D` now cover distance, fixed, gear and rack-and-pinion joints | REFACTOR | The server abstraction (RIDs, spaces, areas, queries) is kept; PhysX owns only the constraint solve and pose integration. Verified by `tests/physics/physx/verify.py`: 17 fixtures across three servers. GPU, articulations and PVD are compiled out (see `REBOT_PHYSX_FINAL_ACCEPTANCE.md`). |
| PhysicsServer2D | `modules/godot_physics_2d/` (9.1k lines) | Unchanged; independent clock not implemented | KEEP | The native 2D server is independent of PhysX, which satisfies "do not implement 2D as 3D physics". Box2D 3.x is not integrated: no code, no dependency, no license record. Status NOT STARTED, not FAIL, because no claim was made. |
| RenderingServer, RenderingDevice | `servers/rendering/rendering_device.cpp` (8.6k lines), `rendering_device_graph.cpp` (2.6k lines), `rendering_device_driver.h` (809 lines) | Unchanged | KEEP | This is already the layered architecture the directive asks for: `RenderingDeviceDriver` is a backend-neutral RHI (buffers, textures, pipelines, command buffers, barriers, fences, swapchains, queries), `RenderingDeviceGraph` is a real render graph that reorders commands and inserts barriers, and `RendererRD` pipelines (`forward_clustered` 6.5k lines, `forward_mobile` 4.8k lines) run on it. A second RHI would be a duplicate. |
| Direct3D 12 backend | `drivers/d3d12/rendering_device_driver_d3d12.cpp` (5.7k lines, 14 files) | Compiled out (`d3d12=no`) in every REBOT build and every hosted job | REFACTOR | The backend exists upstream and needs Mesa NIR static libraries, DirectX headers and optionally the Agility SDK and PIX (`platform/windows/detect.py` lines 232-250, `misc/scripts/install_d3d12_sdk_windows.py`). Those are new build-time and redistribution dependencies that the dependency inventory does not clear yet. Status BLOCKED on the dependency review, not on engineering. |
| Vulkan backend | `drivers/vulkan/rendering_device_driver_vulkan.cpp` (6.6k lines) | Built and exercised on Windows (`verify_relay.py --vulkan`: Forward+ GPU readbacks, `REBOT_LAB_OK path=gpu`) and built on `ubuntu-24.04` (hosted desktop-smoke) | KEEP | Production path on both target platforms. |
| Metal, OpenGL compatibility | `drivers/metal/` (12.1k lines), `drivers/gles3/` (39.2k lines) | Metal unverified (macOS runners never acquired); GLES3 built, not separately tested | KEEP | Nothing REBOT-specific changed; macOS stays NOT TESTED. |
| AudioServer, Input, Navigation | `servers/audio/`, `core/input/`, `modules/navigation_*` | Unchanged | KEEP | No REBOT defect recorded; no replacement justified. |
| EditorNode, docks, Inspector | `editor/editor_node.cpp`, `editor/docks/` (15.0k lines), `editor/inspector/` (19.5k lines) | Additions only: `GameObjectInspector` plugin, "GameObject Scene" root shortcut, Relay "Rebot Physics" debugger dock (addon), project hub | REFACTOR | The docking, undo/redo (`EditorUndoRedoManager`), selection and plugin systems are the ones the directive lists as requirements; they exist and were used. Replacing them with a new UI framework has no measured justification and would discard the inspector and dock plugins REBOT just added. |
| EditorPlugin / extension API | `editor/plugins/editor_plugin.*`, GDExtension | Unchanged; used by `examples/relay/addons/rebot_physics` and `rebot_timeline` | KEEP | Serves as the "REBOT Extension SDK"; renaming it is not a transformation. |
| ProjectSettings | `core/config/project_settings.cpp` | One added setting (`debug/physx/stream_frames`) | KEEP | — |
| Product identity | `version.py`, project manager, themes | `name = "Rebot Engine"`, hub, palette; `short_name` still `godot`, donation link and Asset Library entry still point at Godot services | REFACTOR | The attached project-manager screenshot shows "Fai una donazione" and the Godot Asset Store. Changing `short_name` renames user data folders and config paths for every existing project (migration needed); the external links are a product decision for the owner, listed as open item I01 below. |

## 3. Dependency map (who depends on whom)

```
examples/relay (C#, GDScript, scenes)
  -> Rebot.SDK 1.0.0-dev.8 (RebotBehaviour, RebotComponents.cs) -> GodotSharp glue (generated from ClassDB)
  -> scene/ (Node, Node3D, GameObject3D, PhysicsBody3D, Joint3D, PhysXLink3D)
      -> servers/physics_3d  -> modules/godot_physics_3d (GodotPhysicsServer3D)
                              -> modules/godot_physics_3d/physx (RebotPhysXServer : GodotPhysicsServer3D) -> PhysX 5.7.0 static libs
                              -> modules/jolt_physics
      -> servers/physics_2d  -> modules/godot_physics_2d (no PhysX dependency)
      -> servers/rendering   -> RenderingDevice -> RenderingDeviceGraph -> RenderingDeviceDriver
                                                                            -> drivers/vulkan (built)
                                                                            -> drivers/d3d12 (not built)
                                                                            -> drivers/metal (not verified)
                             -> renderer_rd (forward_clustered, forward_mobile) | gles3 (compatibility)
  -> core/ (Object, ClassDB, Variant, Resource, ResourceUID, OS, threads)
editor/ -> everything above + EditorNode/docks/inspector plugins (GameObjectInspector, hub)
```

No cycle was introduced by REBOT code: the PhysX server depends on the native server, never the reverse; `PhysXLink3D` is scene description only and holds no SDK pointer.

## 4. Defects found by this audit and fixed in this revision

| Id | Defect | Root cause (file) | Fix | Verification |
|---|---|---|---|---|
| R01 | `Relay.pck` differs between two builds of one commit | `editor/export/editor_export_platform.cpp` repacks every scene; `scene/resources/packed_scene.cpp` `_parse_node` assigns a random `unique_id` to nodes that have none; the three Relay scenes had none (34 nodes) | Ids are authored data: `misc/scripts/rebot_scene_ids.py assign` wrote deterministic ids into the `.tscn` node headers (only those 34 header lines changed); `check` runs in the ledger job | `rebot_export_twice.py`: two isolated exports, 194 members, 0 differences |
| R02 | All four `Rebot.*` nupkgs and `Relay.deps.json` differ between builds | NuGet stamps zip members with pack time and source mtimes; `deps.json` records the package SHA-512 | `build_assemblies.py` `normalize_packages` patches only the DOS time fields of local and central headers to `SOURCE_DATE_EPOCH`; compressed streams untouched, so the result is independent of the deflate library | Two consecutive managed builds: 8/8 packages byte-identical |
| R03 | Recompressing members is itself non-reproducible | Python 3.14 on Windows links zlib-ng; the bundled tool interpreter links zlib 1.3.1; identical CRCs, different streams | Rejected approach; recorded here so it is not retried | Measured on this machine |
| P01 | Gear and rack-and-pinion constraints unbound | `PxGearJoint`, `PxRackAndPinionJoint` headers present in the pinned SDK, no binding | `PhysXLink3D.mode` (Distance, Fixed, Gear, Rack and Pinion), `joint_a`, `joint_b`, `ratio`; `fixed` kept as a loadable alias | `tests/physics/physx/gear_link.gd`: ratio 2 gives \(\omega_b = -2\,\omega_a\) within 5 %, rack speed \(|\omega|/\text{ratio}\) within 0.05 u/s, legacy `fixed = true` file loads as `MODE_FIXED` |

## 5. What remains inherited and why that is stated plainly

- Core (`core/`) is Godot's. No `rebot::` namespace exists in native code; adding one around unchanged classes would be the rename the directive rejects.
- The renderer, RHI and render graph are Godot's and already match the requested layering; D3D12 is present but not built.
- The editor framework is Godot's with REBOT plugins and a REBOT project hub.
- 2D physics is Godot's native server; Box2D is absent.
- Licensing: every inherited file keeps its MIT header; `THIRD_PARTY_NOTICES.txt` and `REBOT_THIRD_PARTY_LICENSES.md` list the upstream and third-party terms; the SPDX inventory is regenerated per release check.

## 6. Open items that need the owner, not more code

| Id | Decision | Why it is not taken here |
|---|---|---|
| I01 | Remove or retarget the project manager's donation and Asset Library links, change `short_name` | Product and data-path migration decision (user folders are named from `short_name`). |
| I02 | Build and ship Direct3D 12 | Adds Mesa NIR, DirectX headers, Agility SDK and PIX to the redistribution inventory (`REBOT_FINAL_REDISTRIBUTION_CLEARANCE.md` has no entry for them). |
| I03 | Adopt Box2D 3.x for 2D | New dependency with its own license record and a parallel server; the existing native 2D server is independent and tested. |
| I04 | Make GameObject3D the default root and replace the Scene dock | Questions D02-D05 in `REBOT_ARCHITECTURE_QUESTIONS.md` are unanswered. |
| I05 | Any `rebot::` native namespace or Core rewrite | Requires the replacement plan with regression tests per subsystem; no subsystem has a measured defect that a rewrite fixes. |
