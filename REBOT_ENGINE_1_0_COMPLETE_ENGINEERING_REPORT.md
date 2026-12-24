# Rebot Engine 1.0 | engineering decision: BLOCKED

## Revision and scope

Initial local and remote feature/production-tools: `42ffbe212573c35e0b44bfcedfb9275c22a3b8ae`. Native/editor/SDK code `ddeb6ab32c07fdd4323573e0ec423dcd60c14c3c`. Test harness and workflow `205b53f134b3a180fe3d3afcb23eaa0203e7e623`. Final reviewed implementation checkpoint `74330a64be2c5b6d6e72f1f7bdc76862a4f51198` including the pre-adoption questionnaire. Normal push confirmed by remote ref lookup. This report is a subsequent evidence-only commit: use `git log -1 --format=%H -- REBOT_ENGINE_1_0_COMPLETE_ENGINEERING_REPORT.md` for its SHA rather than embedding a self-referential hash. Master `1d0a6fe97e8e19781f4915dafa6f745f795ce73e` unchanged. No merge, tag, candidate, publication or public binary. The test executables embed the initial SHA because they were compiled before committing; do not identify them as clean release builds.

## Architecture and authoring

Tracked-tree inventory: 14,637 paths at baseline, including 476 core, 852 scene, 1,846 editor, 3,230 module, 544 server and 240 driver files. This is an entry-point and ownership audit, not line-by-line certification. See REBOT_ARCHITECTURE.md and REBOT_ARCHITECTURE_QUESTIONS.md. No unapproved ADRs.

* Startup → scene/register_scene_types.cpp → ClassDB → native GameObject3D → generated C# and GDScript bindings. Parentage drives lifetime, owner drives PackedScene persistence. Node3D remains the transform; a direct public child is a component unless it is another GameObject3D. No mirror graph, additional transform cache or global managed lifetime registry.
* SceneTreeDock → GameObject Scene → existing history and selection → GameObjectInspector → Add Component. Creates genuine mesh, camera, light, body, animation, sound and particle nodes. Select them to edit their native fields. Delete/reparent/duplicate using the existing scene tree. Tag and object layer are independent from rendering and collision masks. Selection rows rebuild on inspection, not a continuously synchronized virtual hierarchy. Legacy Scene dock still available; no default conversion, node-free hierarchy, complete multi-edit or 2D GameObject abstraction.
* Script API: AddComponent(child, persist), GetComponent(native type name), GetComponents(), DetachComponent, SetComponentEnabled and Active. Attach rejects already-parented or nested entities. Detached children become caller-owned. Set the outer owner first before attaching persistent descendants. Process mode and 3D visibility are restored across saves. Explicit child processing overrides, top-level transforms and non-3D visual components retain engine-specific semantics. Native body motion is not copied to a parent. RebotBehaviour consumes enable/disable notifications without changing its local Enabled flag. Existing projects relying on disabled mode without callbacks need compatibility checks.
* ResourceUID → EditorFileSystem → ResourceLoader / PackedScene → scene components. Editor plugins use the existing undo manager, not a parallel history. RenderingServer → RenderingDevice → Vulkan and Forward+; PhysicsServer3D → selected solver; PhysicsServer2D remains separate. AudioServer, Input, NavigationServer, AnimationPlayer and MultiplayerAPI retain their native lifetimes. No new graphics, physics or networking backend. Separate editor/game view and docking code retained. No new wheel, skeleton or fracture runtime.
* Migration: from a matched editor use `--headless --path PROJECT --script ABSOLUTE_PATH_TO_REBOT_WRAP_SCENE_GD -- res://original.tscn Migrated`. Only trusted legacy 3D projects. Creates a fresh top-level directory with a new wrapper referencing the unchanged source. Review root-relative paths, scripts and tracks before selecting it as main. Roll back by using the original; no project settings changed. Not a bulk converter. Existing dynamic scripts still see nodes.

## Reproduction and evidence

Local Windows x64 i7-13620H, RTX 4060 Laptop, MSVC 14.5, Windows SDK 10.0.28000.0, dotnet 11.0.101. Set REBOT_PHYSX=1 with existing pinned 5.7.0 CPU inputs. SCons platform=windows arch=x86_64 module_mono_enabled=yes optimize=none debug_symbols=no d3d12=no angle=no accesskit=no scu_build=yes scu_limit=8 -j7 linkflags=/Brepro for editor and template_release. Regenerate Mono glue then build_assemblies.py. Stale managed assembly negative observation: “Wrapper class not found” on GameObject3D; matched portable build passed. New SDK bytes still use dev.8, so regenerate and use an isolated package cache. Do not publish different bytes under the same version.

Local logs under bin/object-qa-_qmf1dj2: author.log, release.log, bindings.log; T1 objects-final.log from `python modules/mono/tests/rebot/run.py EDITOR`; T2 physics.log from `python tests/physics/physx/verify.py EDITOR`; T3 relay.log from `python modules/mono/tests/rebot/verify_relay.py EDITOR --graph GRAPH --physx --vulkan --export-to NEW_DIR`. All exited 0. T4 = private package scan / gate.log. Raw logs are local; CI reruns tests. The machine was also doing other work. No comparative performance claim.

T1: 2,048 off-tree objects with one component each, construction and lookup 9,945 µs in final pass (86,131 in separate run). One weak-reference teardown check. Managed 90-frame headless samples, median / p95 in ms: baseline 0.006 / 0.006, 256 enabled 0.252 / 0.259, disabled 0.005 / 0.006. Harness-inclusive main-thread allocation 40 bytes/frame in all three. Not GPU time, native leak clearance, import latency or editor responsiveness.

## Mandatory acceptance matrix

PASS means only the test scope in the row. Partial feature sets requiring additional functionality remain open.

| ID | Gate | Status | Implementation and evidence | Limitation / next requirement |
|---|---|---|---|---|
| L01 | Engine build | PASS | SConstruct and scene/register_scene_types.cpp; local MSVC incremental | Not clean build |
| L02 | Editor build | PASS | editor/editor_node.cpp and editor/docks/scene_tree_dock.cpp; author.log, T1 | Windows only |
| L03 | Runtime build | PASS | template_release, release.log, T3 standalone launch | Development flags |
| L04 | Scene serialization fixture | PASS | scene/resources/packed_scene.cpp, modules/mono/tests/rebot/game_object.gd; T1 five cycles, tag/layer, instance path, hidden state and duplicate | No arbitrary project migration guarantee |
| L05 | Component runtime | PASS | scene/3d/game_object_3d.cpp; T1 attach, discovery, disable, re-enable, detach, destruction | 3D, local native class search |
| L06 | Project browser | NOT TESTED | editor/docks, T3 inventory/dependency/favorite smoke only | UID stability across moves, references and full import matrix outstanding |
| L07 | Component Inspector commands | PASS | editor/inspector/game_object_inspector.h; T1 real root action, MeshInstance3D owner, undo and redo | Not full multi-object reset or selection certification |
| L08 | Rendering smoke | PASS | servers/rendering, T3 Vulkan 1765/4096 visible, 3 readbacks; 8 frames, repeated cuts identical | No new renderer or broad GPU matrix |
| L09 | Complete physics | FAIL | modules/godot_physics_3d/physx, T2 16 scenes, 384/384 CCD contacts | Outstanding D gates below |
| L10 | C# fixture | PASS | RebotComponents.cs and RebotCheck.cs; T1 compilation, attribute rejection, lifecycle and counters | Matched assemblies required, no comprehensive hot reload or breakpoint test |
| L11 | GDScript compatibility fixture | PASS | modules/gdscript; T1 legacy script choice, wrapper and old scene hashes, T2/T3 | Not every third-party project |
| L12 | Exhaustive cleanup | NOT TESTED | scene/main/node.cpp; T1 invalidation only | Need allocation instrumented reload soak |
| L13 | Cross-platform | BLOCKED | .github/workflows/rebot-validation.yml, run 51570645108 | No completed full platform matrix |
| L14 | Licenses | BLOCKED | REBOT_RELEASE_SBOM.spdx.json and T4, 462 files, 4 archives CRC and hashes checked | Release scan refused unapproved digests |
| L15 | Reproducibility | PASS (Windows, hosted) | Run 51595246033 at 835a726271: two independent windows-2025-vs2026 replicas, 4/4 archives and 463/463 members identical (compare-unsigned job 159491422866, 0 differences); causes fixed at 4400ae6683 and 835a726271 | Linux/macOS archives are not produced, so byte identity is attested for the Windows set only |
| L16 | Security and dependencies | BLOCKED | T4 449 structural records; staged-diff secret pattern check | No full vulnerability audit, trusted signature or approval |
| B01 | Replacement hierarchy/editor | FAIL | SceneTreeDock extended, not replaced | Approval and full functionality required |
| F01 | Prefab apply/revert | FAIL | PackedScene wrapper, T1 collision refusal and byte preservation | Not a full override editor |
| E01 | Cinematic and audio fixture | PASS | examples/relay, T3 96 frames, two cuts, events and audio start | No output quality certification |
| E02 | AI and multiplayer smoke | PASS | T3 sight/occlusion/forget/hearing, two ENet clients and replies | No WebRTC or long-running replication test |
| E03 | Skeletal animation, blending, state machines, input, navigation, terrain, particle authoring | NOT TESTED | scene/animation, scene/3d, servers, core/input | No complete targeted workload for each |
| E04 | Character controller production coverage | NOT TESTED | scene/3d/physics; T3 2D jump and floor only | No extended step/slope/platform suite |
| M01 | Stable promotion | BLOCKED | remote master unchanged | Requires all mandatory gates and owner sign-off |

## D — remaining physics, separate decisions

Pin unchanged: NVIDIA PhysX 5.7.0 `176bc52d9605cedf79a5631ca42a42716f5f6d9d`. CPU native scene tests retained. See REBOT_PHYSX_FINAL_ACCEPTANCE.md. No CUDA or NVIDIA redistributables added.

| ID | Requirement | Status | Evidence / gap |
|---|---|---|---|
| D01 | Gear | PASS (CPU, Windows) | `PhysXLink3D` MODE_GEAR -> PxGearJoint with hinge drift correction; `gear_link.gd` ratio 2 measured within 0.1 % |
| D02 | Rack and pinion | PASS (CPU, Windows) | MODE_RACK_AND_PINION -> PxRackAndPinionJoint over native revolute + prismatic; rack speed 0.999993 u/s for 2*pi rad/s |
| D03 | General breakability | PASS (PhysX and Jolt, Windows) | `Joint3D.break_force/break_torque` on every inherited joint; `joint_break.gd` force, torque, control and repair cases on PhysX. `joint_load.gd` with Jolt measured 19.6 N for a 19.6 N load on all five joint types, then one break and one repair each. The same fixture on PhysX awaits its first hosted run |
| D04 | Reduced-coordinate articulations | FAIL | No owned articulation graph |
| D05 | GPU PhysX | BLOCKED | Static CPU build only, not Vulkan visibility |
| D06 | PVD/OmniPVD | BLOCKED | Instrumentation disabled by SCsub |
| D07 | Interactive debugger | NOT TESTED | T3 dock registered only |
| D08 | Simulation stepping | PASS (solver, Windows) | `PhysXSimulation` hold/step/speed verified by `stepping.gd`; dock controls present, debugger round trip NOT TESTED |
| D09 | Advanced vehicle workflow | NOT TESTED | No acceptance fixture |
| D10 | Ragdoll workflow | NOT TESTED | No skeletal validation |
| D11 | Destruction | BLOCKED | No reviewed fracture integration |
| D12 | Independent 2D clock | FAIL | Separate simulation servers share clock |
| D13 | Exhaustive leaks | NOT TESTED | L12 |
| D14 | Platform PhysX | BLOCKED | Windows MSVC only |
| D15 | Byte identity | PASS (Windows, hosted) | L15, run 51595246033 |
| D16 | Authorization and signing | BLOCKED | L14, L16 |

## Session of 2026-12-24 (afternoon) — initial `c43207308ddefee429cc2a39ae682c91784958fd`

Environment: Windows 11, Intel i7-13620H, RTX 4060 Laptop, MSVC 14.5, Windows SDK 10.0.28000.0, .NET SDK 11.0.101, Python 3.14.11 (`.venv`), SCons 4.11.1, PhysX 5.7.0 static libraries from `misc/scripts/build_physx.ps1`. Execution environment: Vector shell/python on this machine (file edits, scons builds, headless editor runs, git); no Linux or macOS host, no CMake (the engine builds with SCons), no second agent.

| Commit | Content | Local evidence |
|---|---|---|
| `e8fb472e3f10297703770d73baecc1e6db35e2a7` | Gear and rack-and-pinion couplings on `PhysXLink3D`, fixture, `fixed` alias kept | `verify.py` 17/17 fixtures, `run.py` exit 0 with regenerated C# glue |
| `4400ae66831dbeac261a137cef375a52280dea25` | Deterministic nupkg headers, persisted scene node ids, two-export comparison script, ledger check | 8/8 packages identical across two managed builds; 194/194 export members identical |

Decisions not taken (owner): see `docs/reports/REBOT_CLEAN_ARCHITECTURE_AUDIT.md` section 6 (identity links and `short_name`, Direct3D 12 dependencies, Box2D, default GameObject root, any `rebot::` Core rewrite). The requested `docs/architecture/REBOT_CORE_ARCHITECTURE.md` and `docs/reports/REBOT_CORE_REBUILD_REPORT.md` are deliberately not written: no Core was rebuilt, and a report of a rebuild that did not happen would be the kind of claim this matrix exists to prevent. Decision remains BLOCKED; no tag, release candidate or `master` change.

### Commits of this session after the first three

| Commit | Content | Evidence |
|---|---|---|
| `a4f7479be9` | Architecture audit and report updates | `docs/reports/REBOT_CLEAN_ARCHITECTURE_AUDIT.md` |
| `b24aec39aa` | D08 solver hold / single step / speed, debugger channel, dock controls | `stepping.gd` dv = -4.8999947 for -4.9 expected; `REBOT_PHYSICS_DOCK_OK controls=3` |
| `66e90451b0` | D03 break limits on every inherited `Joint3D` | `joint_break.gd` force, torque, control, repair; suite 19 fixtures |
| `2711cb2bb1` | Nested package members and PE stamps in the release SBOM | 523 components locally; self-comparison 0 differences |
| `835a726271` | `dotnet test -p:GeneratePackageOnBuild=false` so tests stop re-packing the feed | hosted run 51595246033: compare-unsigned success |

Hosted outcome at `835a726271`: ledger, Windows A, Windows B, Ubuntu success; compare-unsigned success (first on this branch); both macOS jobs cancelled before acquiring a runner (NOT TESTED, unchanged). Decision stays BLOCKED on L06, L12, L13 (macOS), L14, L16 and M01; nothing was tagged, released or merged.
