# Rebot development status

## Project Hub

Windows x64 managed editor, development build, not a release candidate. Run the editor with `--project-manager`.

- **TESTED (portable startup)**. The old compatibility rename only populated `_default_project_path` when a legacy value existed. Absent keys returned a nil Variant to two callers; string conversion then turned it into a relative directory name. EditorSettings now registers a normalized value after hydration on either initialization path. Legacy migration is scoped to the loaded profile, not a scan of other installations. An unreadable settings file is backed up before replacement. The project registry is separate.
- **Settings → Projects**: choose an absolute folder and Apply. Creation and a private write probe precede preference updates. Regular installations use the platform Documents directory under `Rebot/Projects`; portable installations use the equivalent under editor data. A second editor-data `Projects` path is tried if needed. If all candidates fail the Hub stays open and offers manual selection. Existing projects never move. A successful write probe cannot guarantee future space or permissions.
- **Functional but incomplete**: Home shows up to five recently edited projects by their existing timestamps, not an activity log. Projects exposes search, tag filtering, favorites, sorting, cards, list and selection actions. The thumbnail is the project icon. The metadata describes the saved engine/format features and starter when known; it does not infer scene type from arbitrary imported games. Removing from the desktop list leaves files intact. Separate desktop disk deletion is restricted to one eligible direct child of the default location, requires its exact folder name and uses the OS trash API. Back up first; recovery is not guaranteed. No destructive tests on user projects.
- Templates are actual starting scenes: empty 2D/3D roots, a platformer, two camera perspectives on a 3D stage, an AnimationPlayer loop and a cinematic dolly. Interactive examples contain GDScript. The C# checkbox controls the new-script language preference, not conversion of sample scripts. The cinematic starter is not a new Timeline editor. Import checks the local configuration before registration. The Asset Library exposes local project/ZIP import and explicit opt-in to the upstream online service, not a local asset index or an independent cloud catalog. Only import trusted packages.
- **Windows verification**: incremental native build with managed support. Run `python misc/scripts/test_rebot_hub.py bin/godot.windows.editor.x86_64.mono.console.exe` on an NTFS volume with the managed directory beside the editor. All 19 cases passed on the final incremental build (17.21 s build time). The suite uses disposable self-contained copies and a temporary deny ACL, not the current user's settings. A separate development-only harness exercised the real rendering path, changed the default path, generated and registered seven projects, switched dark/light and filtered the list. Each project loaded headlessly for 15 frames. The harness was removed before the final build. The rebuilt launcher reopened the seven-project registry in a disposable profile with OpenGL. This is not a full mouse, game-input, network or end-to-end export test.
- **Pending**: automated dialog interactions, deletion safeguards on disposable data, rename/duplicate workflows, opening in a child editor, Follow System on OS changes, localization, small-screen and multi-DPI checks, nonportable and non-Windows checks, asset inventory and download/cache management, full preview gallery, per-project relocation and expanded advanced preferences. No new public binaries, packages or tags.

## Milestone history

**Current: [Milestone 8](REBOT_MILESTONE_8.md) · [Feature register](REBOT_FEATURE_STATUS.md) · [Release gates](REBOT_RELEASE_CHECKLIST.md).** The earlier baseline and next steps below are retained as historical evidence, not the latest status.

[Roadmap](REBOT_ROADMAP.md) · [Audit](REBOT_ARCHITECTURE.md) · [Changelog](REBOT_CHANGELOG.md)

Status applies only to the stated Rebot deliverable, not to upstream capabilities. Unlisted requested features are **NOT STARTED**. Vocabulary: NOT STARTED, RESEARCH, ARCHITECTURE, IN DEVELOPMENT, IMPLEMENTED, TESTED, PRODUCTION READY.

| Phase | Deliverable | State |
| --- | --- | --- |
| 1 | Tracked tree inventory and subsystem audit | IMPLEMENTED |
| 1 | Windows x64 managed editor, bindings and shader builder fixtures | TESTED |
| 2 | New project preference initialization | IMPLEMENTED |
| 2 | Script dialog language selection and remembered choices | TESTED |
| 2 | Workspace boundaries | ARCHITECTURE |
| 2 | Original identity and dock presets | NOT STARTED |
| 3 | New solution generation, opt-out compile and SDK integration | TESTED |
| 3 | Main-thread RebotBehaviour callbacks, enable state and ordering | TESTED |
| 3 | RebotField, RebotHeader, RebotRange: serialization, metadata and invalid range diagnostic | TESTED |
| 3 | Visual Inspector interaction and custom drawers, broader component API, migration tools, debugging and export enhancements | NOT STARTED |
| 4 | PhysX server compatibility strategy | ARCHITECTURE |
| 5–6 | Clip, Animator and Timeline contracts | ARCHITECTURE |
| 7–9 | RD/RT, native 2D and VFX audit | RESEARCH |
| 10 | AI training boundary and runtime design | ARCHITECTURE |
| 11 | Multiplayer session and transport design | ARCHITECTURE |
| 12 | Audio/video synchronization design | ARCHITECTURE |
| 13–14 | Asset, queue and studio workflow design | ARCHITECTURE |
| 15 | Release and performance matrix | NOT STARTED |

## Local verification — 2026-12-23

Code revision `bd8581029d` on `feature/rebot-managed-lifecycle`. Follow [build and checks](REBOT_CSHARP.md) to repeat. The checkout began at Godot 4.9 dev `1d0a6fe97e`. These are development checks, not production qualification.

- Windows x64, Core i7-13620H, 16 GiB installed, MSVC 14.5 as detected by SCons, Windows SDK 10.0.28000.0. Python 3.14.11, SCons 4.11.1, .NET SDK 11.0.101 targeting net10.0. Local caches, no new runtime dependency. Managed editor, 6 jobs, SCU limit 8, unoptimized, no debug symbols, ANGLE/AccessKit/D3D12 disabled. Initial native build 285.93 s; final incremental build 16.44 s (not a clean rebuild). Glue generation, managed Debug/Release API build and editor tools/SDK packaging succeeded.
- Five shader builder fixture comparisons passed. Existing managed generator suite: 44 passed, 0 failed, 0 skipped. `git diff --check` passed.
- The temporary headless editor plugin exercised five real ScriptCreateDialog cases (legacy default, managed preference, two remembered overrides, stale metadata) and invoked the C# solution menu. It sets the preference directly, not through the graphical Project Manager. The latter's initialization hook was compiled and reviewed, not exercised through UI automation.
- Built an opt-out project declaring its own RebotBehaviour type. The negative build for a reversed range produced `REB0101` as required. The generated opt-in game compiled against the local SDK; both successful test game builds had zero warnings and zero errors. The headless scene verified property list hints, private data loaded from the scene, disabled startup, ordering, delta, re-entry, cancellation and destruction. This does not validate Inspector widgets, editor hot reload or exported games.

### Smoke measurement

Single headless `--fixed-fps 60` run, 10 warmup and 90 measured idle intervals per case, stopwatch wall time (not simulated time). Each active counter is an otherwise empty RebotBehaviour incrementing on LateUpdate. The harness checks exactly 100 callbacks per active counter and none after disabling. The baseline still includes the runner and a disabled probe.

| Case | Median ms | p95 ms | Current-thread managed bytes/frame (integer average) |
| --- | ---: | ---: | ---: |
| Baseline | 0.006 | 0.006 | 40 |
| 256 active | 0.243 | 0.412 | 40 |
| 256 disabled | 0.006 | 0.006 | 40 |

Includes the frame-await harness. No allocation claim about other threads or native memory. Not a rendered-game benchmark or a regression threshold.

### Next gates

1. Give development packages distinct version identities without rewriting old projects; validate cache isolation and installation outside the checkout. Add an editor template only where the SDK feature is actually available.
2. Test native-only and managed builds in CI, Project Manager creation, visual Inspector undo/save/reopen, repeated reload, exception teardown and at least one exported desktop game. The full native test suite and GPU tests have not run.
3. Build the first clip-to-two-camera sequence fixture and use it to test preview versus offline sample alignment. Keep current renderers and physics defaults until replacements pass the [roadmap](REBOT_ROADMAP.md) gates.
