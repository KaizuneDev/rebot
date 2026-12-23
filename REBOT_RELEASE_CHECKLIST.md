# 1.0.0 release checklist | NO GO

All mandatory gates must be green before a stable tag or upload. A local preview is not an RC.

- [ ] A — identity: validate marks across platforms, package identity, clean restore and complete attribution inventory.
- [ ] B — editor: Project Manager, workspace restore, visual Inspector, save/reopen, undo/redo and screen scale matrix.
- [ ] C — scripting: generated SDK projects, lifecycle, diagnostics, reload, standalone execution and clean-machine runtime.
- [ ] D — production: clips, Animator transitions, timeline authoring and repeatable sound/cuts on preview and export.
- [ ] E — systems: real renderer/GPU, native 2D and 3D, simulation, audio, VFX, perception, two-client networking and video tests.
- [ ] F — quality: clean rebuilds, soak, performance budgets, failure recovery, third-party review, package reproducibility, signed binaries, verified hashes and user docs.
- [ ] Check tag availability and publish RC, test downloads and clean installation before promoting. Never publish from this checklist automatically.

### Evidence available, not gate closure

| Gate | Passed subset | Still blocking |
| --- | --- | --- |
| A | Rebot package restore, brand resources, Windows compile | distribution rights inventory, cross-platform review |
| B | Headless launch, dock interaction and managed Inspector persistence | visual layouts, Project Manager and resolution tests |
| C | SDK, lifecycle, negative compile, two exported checks | reload, dependencies, fresh-machine installation |
| D | Repeated frame sampling, cut, event and sound in Relay | repeated frame on capture, transitions, editor coverage and sample alignment |
| E | One Forward+ capture and native 2D collision smoke | 3D physics, unsupported devices, AI, video, networking and VFX validation |
| F | Local native and managed builds and smoke tests | reproducible clean builds, release licensing, signing, soak and platform QA |

## Evolution gate — NOT READY

- [x] Windows x64 incremental editor, template, generated glue, managed build and 44 generator tests. [Compatibility](REBOT_COMPATIBILITY.md)
- [x] Disposable Relay Inspector save/reopen, undo/redo, graph picker and traversal, direct asset users, 96-frame dock render. Two repeated PNGs compared with explicit cameras in editor player and export.
- [x] [Standalone Windows smoke](REBOT_EXPORT.md), native 2D, dual-server 3D fixture, CPU/GPU visibility, ENet loopback, perception. [Benchmark limitations](REBOT_BENCHMARKS.md)
- [x] Unsigned QA manifest verified. An intentionally changed digest in a disposable manifest was rejected.
- [ ] Rebuild from clean source twice, check reproducibility and installation without build machine caches. Review the full [dependency ledger](REBOT_THIRD_PARTY_LICENSES.md), notices, signing, rollback and package publication rights.
- [ ] Revalidate Hub create/import/settings, accessible editor layouts, failing drivers, real audio/video output, networking outside loopback, X-platform startup and soak tests. Do not promote experimental features by default.
- [ ] PhysX server is not implemented. Select, license, implement and run parity matrix before switching. No public release or RC tag authorized by these partial results.

## Final QA update — not a release

The older statement that there is no PhysX server is superseded by the experimental CPU provider. Native and exported scene checks now pass for the tested subset. Keep distribution closed. See REBOT_ENGINE_1_0_FINAL_REPORT.md for authoritative gates.
