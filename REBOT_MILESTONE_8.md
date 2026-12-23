# Milestone 8 | Windows development preview

**Not a release candidate.** Start: `feature/rebot-managed-lifecycle` at `17c8899093`, Godot 4.9 dev ABI. Continue on `feature/m8-windows-preview`. No tag, upload or package publication until the [gates](REBOT_RELEASE_CHECKLIST.md) pass.

## 23 December 2026 baseline

Enumerated all 14,518 tracked paths, 59 module configurations and scanned C++, headers, C#, shaders, GDScript and build sources for fork integration points. Reviewed the prior 30-file delta, subsystem boundaries and project generation, packaging, export, editor resource and template paths. This is a tree-wide inventory and targeted code review, not a line-by-line audit. See [architecture](REBOT_ARCHITECTURE.md), [previous roadmap](REBOT_ROADMAP.md) and [notices](THIRD_PARTY_LICENSES.md).

Windows x64 MSVC 14.5 on i7-13620H, .NET SDK 11.0.101 and net10.0. Incremental managed editor rebuild: 55.50 s. Shader fixture checks passed; source generators 44/44; temporary editor project, negative range diagnostic, opt-out build and headless lifecycle checks passed. Main-thread bytes per measured frame: 40 including harness. Frame times (median/p95 ms, 90 frames): baseline 0.033/0.101, 256 active 1.623/2.428, 256 disabled 0.017/0.035. Headless, unoptimized, not a GPU benchmark. High run-to-run variance vs prior run: do not treat a single timing as a regression threshold.

## Integration decisions

- Keep native class and assembly names, project format and build target identifiers as compatibility contracts. Separate product identity from ABI. Avoid overwriting user preferences or automatically migrating SDK families.
- Four real packages only: MSBuild SDK, runtime bindings, editor bindings, generators. Resolve the entire graph from a local feed in an isolated cache. Test missing opt-in, generated projects and invalid input before export.
- Author an actual scene and use absolute frame sampling, not accumulated playback offsets. Test real property, cut, sound and signal effects in editor builds and in a separately launched Windows player.
- No new vendor middleware. Preserve upstream notices; require transitive package, codec and target-specific redistribution review before shipping.
