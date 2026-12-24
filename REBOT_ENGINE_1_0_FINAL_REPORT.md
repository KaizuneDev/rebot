# Rebot 1.0 release decision — BLOCKED

Branch feature/production-tools. Baseline `dd0b46045fb11088e264677be2e55e2f4be51beb`. Native Windows validation `cab7ac004c610a922ca806a65de451d3ba39d64c` with managed bridge and restricted package fix `f8aab9e6af285afbd08ea452875e4dd82582ea2b`; evidence checkpoint `9fba1cc803`. Private QA only. No RC, stable tag, approved distribution, trusted publisher signature or public release URL.

| Release requirement | Final status | Evidence |
|---|---|---|
| PhysX joint compatibility | FAIL | Native D6 drive, reversal and spring regression passed. Distance and breakable constraints excluded. |
| Collision exceptions | PASS | Runtime body-pair suppression, restoration, trigger isolation and disabled child on three backends. No persistent arbitrary RID claim. |
| Custom inertia | PASS | Principal moments and center round-trip, mass update and automatic compound cases. Arbitrary off-diagonal editing excluded. |
| CCD stress tests | PASS | 384/384 contacts, no observed tunneling or invalid states in fixture. |
| Physics debugging | FAIL | Existing trace/contact buffer; full requested overlays absent. |
| Unsupported-space handling | PASS | Tested unsupported plane, whole-space fallback, restored native contacts. Not exhaustive fault injection. |
| Linux hosted failure resolved | BLOCKED | Missing callable_mp declaration addressed; no final passing run yet. |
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
