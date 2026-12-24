# Rebot 1.0 release decision — BLOCKED

Branch feature/production-tools. Baseline `dd0b46045fb11088e264677be2e55e2f4be51beb`. Native Windows validation `cab7ac004c610a922ca806a65de451d3ba39d64c` with managed bridge and restricted package fix `f8aab9e6af285afbd08ea452875e4dd82582ea2b`; evidence checkpoint `9fba1cc803`. Private QA only. No RC, stable tag, approved distribution, trusted publisher signature or public release URL.

| Release requirement | Final status | Evidence |
|---|---|---|
| PhysX joint compatibility | FAIL | Native D6 drive, reversal and spring regression passed. Superseded by the native distance and fixed break tests below; general joint parity still incomplete. |
| Collision exceptions | PASS | Runtime body-pair suppression, restoration, trigger isolation and disabled child on three backends. No persistent arbitrary RID claim. |
| Custom inertia | PASS | Principal moments and center round-trip, mass update and automatic compound cases. Arbitrary off-diagonal editing excluded. |
| CCD stress tests | PASS | 384/384 contacts, no observed tunneling or invalid states in fixture. |
| Physics debugging | FAIL | Relay dock and native samples passed; live UI, complete visualization and controls not accepted. |
| Unsupported-space handling | PASS | Tested unsupported plane, whole-space fallback, restored native contacts. Not exhaustive fault injection. |
| Linux hosted failure resolved | PASS | Original compile/smoke failure resolved in Ubuntu jobs 159315871960 and 159326781901. Not Linux PhysX certification. |
| Windows hosted CI | BLOCKED | Baseline Windows jobs passed. Changed release inputs not certified. |
| Linux hosted CI | BLOCKED | Historical build failed; source-fix run outstanding. |
| macOS hosted CI | BLOCKED | Both jobs cancelled without assigned runner. |
| Independent native build A | PASS | Baseline clean hosted job 159027726322 passed through private packaging. |
| Independent native build B | PASS | Baseline clean hosted job 159027726321 passed through private packaging. |
| Native artifact comparison | FAIL | All four baseline ZIP pairs differed. See REBOT_NATIVE_BUILD_COMPARISON.md. |
| Complete redistribution clearance | BLOCKED | Two restricted interop packages excluded, six notices pinned. Independent review remains open. |
| Exact release artifact audit | BLOCKED | Only local QA set exists. Four private archives and 450 SPDX entries checked. |
| Authenticode | BLOCKED | 25 unsigned PE occurrences including engine executables. No approved signer. |
| Apple signing and notarization | BLOCKED | No usable bundle, identity, acceptance or ticket. |
| GitHub artifact attestations | BLOCKED | No protected signature run or attested release subject. |
| Clean installation | NOT TESTED | Fresh directories on a developer workstation only. |
| Upgrade validation | BLOCKED | Isolated previous profile preserved settings and 27 project files. Installer upgrade not tested. |
| Recovery validation | BLOCKED | Damaged settings backup and truncated SDK rejection verified. No interrupted installer rollback. |
| Sustained execution | NOT TESTED | Short 181 s headless run exited 0; long CPU/GPU/audio soak not performed. |
| RC creation | BLOCKED | Engineering, legal and independent QA gates open. |
| Independent RC validation | NOT TESTED | No actual candidate download. |
| Stable release publication | BLOCKED | No accepted candidate; no publication permitted. |

Evidence: REBOT_FINAL_STAGE_AUDIT.md, REBOT_PHYSX_FINAL_ACCEPTANCE.md, REBOT_FINAL_PLATFORM_MATRIX.md, REBOT_NATIVE_BUILD_COMPARISON.md, REBOT_FINAL_DEPENDENCY_INVENTORY.md, REBOT_FINAL_REDISTRIBUTION_CLEARANCE.md, REBOT_SIGNING_AND_PROVENANCE_REPORT.md, REBOT_CLEAN_MACHINE_QA_REPORT.md and REBOT_RC_INDEPENDENT_ACCEPTANCE.md. Local diagnostics: bin/final-stage-x77mr5_y. Private binaries: bin/RebotFinalStageQA. Check the current head on [GitHub Actions](https://github.com/KaizuneDev/rebot/actions/workflows/rebot-validation.yml) before re-evaluating. The earlier manifest, root checksums and CycloneDX document are historical, not the new QA set.

The earlier report is retained in Git at `dd0b46045fb11088e264677be2e55e2f4be51beb`.

## Physics follow-up — `afa47cc6286c12009f713807c2a66a029a20b29c`

Verified remote push; see REBOT_NVIDIA_PHYSX_ADVANCED_INTEGRATION.md. Historical results above do not certify this build. No release authorization.

| Requirement | Status | Evidence |
|---|---|---|
| Distance/fixed behavior and break/repair | PASS | Serialized link_roundtrip, 290 ticks, two break events. |
| Windows local native, managed, editor, export | PASS | 16 scene runs and Relay verification exited 0, including dock registration, Vulkan visibility, native contacts and exported game. |
| GPU simulation | BLOCKED | CPU-only SDK; explicit GPU request warning tested. |
| Full debugger and constraints | FAIL | No general joint break parity, gears, remote overlay acceptance or step controls. |
| Hosted build matrix and fresh independent comparison | BLOCKED | Workflow 51566221931 started; previous run 51552154949 still had ten member differences. |
| Redistribution and publication | BLOCKED | Private scan 447 records; 460 SPDX file entries. No exact digest approval, signature or RC. |

## GameObject development gate — 74330a64be2c5b6d6e72f1f7bdc76862a4f51198

Local Windows native editor, template, managed and scene fixtures PASS. Mandatory release decision BLOCKED. No master merge or release. See REBOT_ENGINE_1_0_COMPLETE_ENGINEERING_REPORT.md for scope, caveats, measurements, architecture decisions and matrix. Earlier binary counts refer only to prior private snapshots.

## Addendum — gear/rack couplings and reproducibility fixes (2026-12-24)

Commits `e8fb472e3f10297703770d73baecc1e6db35e2a7` and `4400ae66831dbeac261a137cef375a52280dea25` on `feature/production-tools`. D01 and D02 move to PASS on Windows CPU with `tests/physics/physx/gear_link.gd` (suite now 17 fixtures). The ten reproducibility differences of every hosted comparison since 51552154949 are explained and fixed at their source (NuGet member timestamps; random `unique_id`s assigned to Relay scene nodes on export repack); locally two managed builds and two isolated exports are byte-identical. The hosted gate L15 stays FAIL until a run at or after `4400ae6683` confirms it. Architecture classification for the clean-engine directive: `docs/reports/REBOT_CLEAN_ARCHITECTURE_AUDIT.md`. Release decision unchanged: BLOCKED.

Follow-up the same day: run 51595246033 at `835a726271` reports `compare-unsigned` success (two independent Windows replicas, 463/463 members identical), after the third cause — the source-generator test build re-packing two packages — was found and fixed. L15 moves to PASS for the Windows archive set. D03 (break limits on inherited joints) and D08 (solver stepping controls) also move to PASS on Windows CPU. Decision unchanged: BLOCKED on the remaining gates; no tag, release or merge.
