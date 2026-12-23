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

## Implementation and verification record

- `Rebot.SDK`, `Rebot.Engine`, `Rebot.Editor` and `Rebot.Generators` at `1.0.0-dev.8`. Local generation and isolated restore, negative compile, opt-out, 10 template source substitutions, real lifecycle tests passed. New package readmes and license files included. Runtime still uses GodotSharp assembly names and RebotEngine API. The source generation suite passed 44/44 after changes. Actual template menu execution for every permutation, project references and hot reload still need wider validation.
- Original two-tone R mark, wordmarks, splash, ICOs and Rebot Night preset. Eight SVG sources parse; Windows icons contain seven sizes each. Desktop editor and native template compiled with the Rebot display name and the upstream core version. No claim that all localized strings, platforms or settings have been rebranded.
- Native managed Windows template built from source in 1123.74 s; the branded incremental native editor build took 48.01 s. No clean dual rebuild. Git hashes embedded in local binaries reflect build start during development, not the final documentation commit. Do not distribute them as tagged artifacts.
- Managed test overhead after rebuild (single run, timings in ms median/p95): baseline 0.032/0.044; 256 enabled 1.445/2.002; 256 disabled 0.018/0.030. Main-thread managed bytes per frame 40 in all cases. Not a production benchmark.
- `examples/relay`: 96 frames at 24 fps with five animation tracks, two Camera3D nodes, a generated PCM cue and a managed signal. Verified the actual viewport camera on every sample, transform equality across two passes, transition timing, audio startup, one marker per pass and silent seeking. The event's visual tween is a live effect, **not** deterministic state reconstruction. A project plugin provides an editable four-lane dock; the sample is not a general Timeline engine. The tests did not exercise all drag/drop or unsaved preview restoration cases.
- Headless editor UI check exercised real Inspector controls using `EditorProperty.emit_changed`: Pulse 2 → 3.5, undo, redo, save without a dummy-driver thumbnail, reload from disk ignoring resource cache, Timeline Next from frame 47 to 48. This is not full visual QA. On the final separate run: build 1.16 s, import 19.14 s, Relay 1.61 s, Signal Run 1.54 s, Inspector/editor process 31.73 s. Times include process launch and shutdown.
- Forward+ capture on NVIDIA GeForce RTX 4060 Laptop GPU, Vulkan 1.4.341, 960 by 540. Engine reported 96 frames in 14 s; CPU render 2.21 ms/frame, GPU render 1.53 ms/frame, encoding 8.95 ms/frame. 95 distinct PNG hashes (one repeated early frame), 192,000 stereo frames at 48 kHz and nonzero audio at approximately 1.004 s. Actual first-shot and second-shot images inspected. Capture used the previously built development editor before the branding relink; not evidence of determinism for rendered frames or of RT. Investigate startup duplication and cue latency before film release.
- Windows release-template export initially failed without the solution. Added `Relay.sln`; release builds disallow scene path overrides, so the two-dimensional check now goes through the actual game scene switch. The final export operation took 27.02 s. Launched the standalone player via its console wrapper from the export directory: managed 3D pass 5.62 s, native 2D floor contact, jump and raycast pass 1.09 s. Managed output includes the engine bindings and CLR, not the editor bindings. Separate `dotnet publish` checked the same boundary. These are local tests on a development host, not installation QA.

## Decision

No release candidate or public publication. See [the checklist](REBOT_RELEASE_CHECKLIST.md) for blockers. No external SDK binary was added to the source tree. No new third-party code is required for the samples. All generated movie, build, cache and local export outputs stay outside source control except original sample assets and a compressed preview.

### Post-staging QA

All three private ZIP files passed CRC checks and independent SHA-256 comparison against the generated manifest. Extracted the game separately and launched it twice, confirming both REBOT_RELAY_OK and REBOT_2D_OK. The editor archive was separately extracted, the sample built from the included SDK feed with a new NuGet package cache, imported in portable mode and executed (REBOT_RELAY_OK). These checks were on the development machine with installed runtimes; no public credentials, uploads or tags were used. The source checkout includes these post-staging notes; the archived guides precede them.
