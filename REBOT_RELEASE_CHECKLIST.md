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
