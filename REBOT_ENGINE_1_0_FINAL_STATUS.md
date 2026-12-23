# REBOT ENGINE 1.0 — release decision: BLOCKED

Source: `feature/production-tools`, local baseline `17ac4c429a`. Engineering checkpoint `a0ccb44416`. This report is a snapshot, not a pass for a moving branch. No release tag, RC, release URL, upload of QA binaries or stable distribution. Windows development evidence only. Linux and macOS excluded. A failure indicates a missing requirement or a failed check; blocked means missing prerequisites or an incomplete run. A scoped pass does not imply full product acceptance.

| Requirement | Status | Evidence |
|---|---|---|
| PhysX joint parity | FAIL | Six serialized constraints created real spherical, revolute, prismatic, fixed and D6 objects and a dynamic spring returned to target. Dedicated distance, break thresholds and full drives excluded. See REBOT_PHYSX_COMPATIBILITY.md. |
| Collision exceptions | PASS | Scoped to runtime pair suppression/re-enable, layer/area isolation and disabled children. Three servers returned REBOT_FILTER ticks=240 trigger=2/2. No automatic serialization of arbitrary RID lists. |
| Custom inertia | PASS | Scoped to rigid principal moments and custom COM. REBOT_MASS read back (2,3,4) then (4,5,6) at (0.1,0,0); compound and custom scene reloaded. Not arbitrary tensor editing. |
| CCD stress tests | PASS | 384/384 launched shots with contacts, zero observed tunnels or invalid states at 30/60/120 Hz in the bounded fixture. |
| Physics debugging | FAIL | Added debug contact points and trace output; specialized overlays and visualization noninterference not fully tested. |
| Unsupported-space handling | PASS | Plane fallback and restoration test: two expected warnings, rest 0.5, 95 native steps/120 contacts after restoration. Failure injection not certified. |
| Dependency identification | PASS | Scoped to three previously missing groups: 16 font, 10 header-family, 16 misc declarations; 69 roots; zero unclassified roots. Per-component terms remain open. |
| Redistribution clearance | BLOCKED | Explicit release verification exited 1: no reviewed approval for these exact bytes. Requires transitive, static link, notices and license review; REBOT_REDISTRIBUTION_CLEARANCE.md. |
| Windows hosted CI | BLOCKED | Run 51458962608: both pinned PhysX builds succeeded; editor/template steps still running at snapshot, no hosted export result. |
| Linux hosted CI | FAIL | [Ubuntu job](https://github.com/KaizuneDev/rebot/actions/runs/51458962608/job/159019368549) entered the native/build/test step and exited 2. Log API HTTP 403. Added diagnostic annotations and failure log retention; cause not yet established. |
| macOS hosted CI | NOT TESTED | ARM64 and Intel jobs submitted, queued at snapshot. No verified bundles. |
| Isolated build A | BLOCKED | Hosted Windows A job 159019368470 started; no complete release artifact set. |
| Isolated build B | BLOCKED | Hosted Windows B job 159019368415 started; no complete release artifact set. |
| Build comparison | BLOCKED | Two local independently restored managed builds matched four hashes, not two independent native releases. See REBOT_REPRODUCIBLE_BUILD_REPORT.md. |
| Authenticode | BLOCKED | Get-AuthenticodeSignature returned NotSigned for editor. No provisioned signing identity or protected signing run. |
| Apple signing/notarization | BLOCKED | No verified bundle, keychain identity or notarization receipt. |
| GitHub attestations | BLOCKED | Manual workflow prepared and syntax checked only. No approved signed subject, attestation or independent provenance result. |
| Clean-machine installation | NOT TESTED | Isolated directory and profile launches on the development PC are not clean-machine validation. |
| Upgrade recovery | NOT TESTED | No clean prior-version snapshot or interrupted update/rollback trial. |
| RC acceptance | BLOCKED | No genuine RC was eligible. REBOT_RELEASE_CANDIDATE_TEST_REPORT.md and REBOT_RC_ACCEPTANCE_REPORT.md. |
| Official GitHub release | BLOCKED | Source branch only. No RC or stable tag created. No download verification. |

## Reproducible evidence and handoff

- [Initial validation](https://github.com/KaizuneDev/rebot/actions/runs/51458538690) failed before builds. Reproduced missing generated Mono version properties without build outputs. Fixed source-only dependency check in `1c4821855d`; the [second ledger](https://github.com/KaizuneDev/rebot/actions/runs/51458962608/job/159019141130) passed. That run predates the expanded source lock and later tests. The [separate upstream style job](https://github.com/KaizuneDev/rebot/actions/runs/51458962582/job/159019337656) reported prek exit 1. Ruff check and format, mypy, codespell and file-format were exercised locally on changed scripts; not proof of a full hosted pass. Check [latest run for the exact SHA](https://github.com/KaizuneDev/rebot/actions/workflows/rebot-validation.yml?query=branch%3Afeature%2Fproduction-tools) before accepting anything.
- Re-run `python tests/physics/physx/verify.py <editor>`: 14 scenes including three-server comparisons. Use `python modules/mono/tests/rebot/verify_relay.py <editor> --graph <capture> --vulkan --physx --export-to <empty-output>` for editor, rendering, cues, assets and player. Local evidence under bin/closure-era2yvej: editor2.log, template.log, packaged-physics.log, regression.log, restart.log and cpu.log. The earlier checked-in manifest and SBOM belong to the previous QA snapshot, not this build.
- Private artifacts only: bin/RebotClosurePackages; four SHA-256 verified archives, 370 member records, 22 library records and 42 source declarations. The exact hashes are in the reproducibility report. Repeat `python misc/scripts/rebot_release_check.py --archives bin/RebotClosurePackages` and then `--release`; approval failure is mandatory until independently cleared. Review the trust boundaries in REBOT_SECURITY.md. No shipping of this mixed incremental build even if those hashes are subsequently approved.
