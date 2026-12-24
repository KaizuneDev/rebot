# Platform matrix | release blocked

Historical job results: [51461439724](https://github.com/KaizuneDev/rebot/actions/runs/51461439724) at `dd0b46045fb11088e264677be2e55e2f4be51beb`. Corrected source job snapshot: [51548870070](https://github.com/KaizuneDev/rebot/actions/runs/51548870070) at `cab7ac004c610a922ca806a65de451d3ba39d64c`. Never combine passes from different revisions into a stable release claim.

| Target | Native | Managed | PhysX | Standalone | Evidence |
|---|---|---|---|---|---|
| Windows x64, developer PC | PASS | PASS | PASS | PASS | Incremental MSVC, CPU only, 15 scene tests and independently launched Relay. New packaging changes tested locally, not platform certification. |
| Windows x64 hosted baseline | PASS | PASS | PASS | PASS | Jobs 159027726322 and 159027726321. Separate byte comparison failed. |
| Windows corrected hosted | BLOCKED | BLOCKED | BLOCKED | BLOCKED | Jobs 159315871828 and 159315871911 in progress at review; fresh run required for changed managed bridge. |
| Linux x64 Ubuntu 24.04 | BLOCKED | NOT TESTED | NOT TESTED | NOT TESTED | Baseline GCC compile failed; job 159315871960 in progress at review. |
| Apple ARM64 | BLOCKED | NOT TESTED | NOT TESTED | NOT TESTED | 159315871790 cancelled before runner assignment; GitHub reported hosted runner capacity. |
| Apple Intel | BLOCKED | NOT TESTED | NOT TESTED | NOT TESTED | 159315871952 cancelled without runner assignment. |

Linux baseline job 159027726243 failed at project_hub.cpp:159/310/315/348 and hub_downloads.h:153/259. GCC reported callable_mp undeclared; only SCU builds obtained the macro transitively. Added direct includes in both translation units at 4a7ec19c73. No test or subsystem disabled. Compiler annotations were available; the private log endpoint returned HTTP 403. The corrected source must finish a complete Linux build to close the gate. Windows-only MSVC PhysX integration does not provide Linux or Apple PhysX. Non-Windows jobs are native/managed smoke tests, not complete Vulkan/audio, notarization or independent platform export certification.

## Follow-up for PhysX links

* PASS — historical Ubuntu compile/smoke failure resolved: corrections passed jobs 159315871960 and 159326781901. Windows A/B passed jobs 159326781867 and 159326781732 on `ea825173855ba3bf31917d04fd9be15526dbab51`. Comparison still FAIL. Both Apple jobs 159326781820 and 159326781824 cancelled. No Linux/Apple PhysX binary or native runtime validation inferred.
* PASS — local incremental Windows x64 MSVC 14.5 / Windows SDK 10.0.28000.0 editor, release template, regenerated managed glue, assemblies and exported Relay on the changes committed as `afa47cc6286c12009f713807c2a66a029a20b29c`. The binaries embed the checkout's parent revision because validation preceded commit.
* BLOCKED — [new workflow](https://github.com/KaizuneDev/rebot/actions/runs/51566221931), snapshot after push: ledger 159373401956 succeeded, Windows A 159373656000 / B 159373655560 and Ubuntu 159373655782 running, macOS ARM 159373655817 and Intel 159373655827 queued. Do not inherit a green result from the previous source.

## GameObject build — 74330a64be2c5b6d6e72f1f7bdc76862a4f51198

Windows x64 local PASS for editor, template_release, generated glue, managed assemblies, scene tests and Relay standalone startup on the development PC. [Hosted workflow 51570645108](https://github.com/KaizuneDev/rebot/actions/runs/51570645108) snapshot: source ledger 159388269799 PASS; Windows A 159388430835 / B 159388430751 and Ubuntu 159388430862 running; macOS ARM 159388430759 and Intel 159388430704 queued. Hosted release gates BLOCKED until results verified. The managed GameObject suite is now a required step of both Windows jobs. No Apple or Linux runtime support inferred.

## Hosted run 51570645108 — source `74330a64be`, completed 2026-12-24T11:29:36Z

| Job | Runner | Conclusion | Evidence |
|---|---|---|---|
| ledger | ubuntu-24.04 | success | job 159388269799 |
| windows-physics (A) | windows-2025-vs2026 | success | job 159388430835 (editor + template, managed build, `run.py`, `verify.py`, Relay export, packages) |
| windows-physics (B) | windows-2025-vs2026 | success | job 159388430751 |
| desktop-smoke ubuntu-24.04 x86_64 | ubuntu-24.04 | success | job 159388430862 (Linux editor build + Relay verification) |
| desktop-smoke macos-15 arm64 | macos-15 | cancelled | job 159388430759: "The job was not acquired by Runner of type hosted even after multiple attempts" |
| desktop-smoke macos-15-intel x86_64 | macos-15-intel | cancelled | job 159388430704: same runner-acquisition failure |
| compare-unsigned | ubuntu-24.04 | failure | job 159404669851: 10 member differences (root causes and fixes in `REBOT_NATIVE_BUILD_COMPARISON.md`) |

Runs 51571063865 (`c43207308d`, documentation only) show the same pattern. macOS remains NOT TESTED: no macOS job has executed in any run of this branch; this is runner capacity, not a build failure, and it is not evidence either way. Windows x64 and Linux x86-64 builds PASS at `74330a64be`; the gear/rack and reproducibility commits (`e8fb472e3f`, `4400ae6683`) have not been through the hosted matrix yet at the time of writing.

## Hosted run 51584948293 — source `a4f7479be9` (gear/rack, reproducibility fixes, audit)

| Job | Runner | Conclusion | Evidence |
|---|---|---|---|
| ledger (now includes `rebot_scene_ids.py check`) | ubuntu-24.04 | success | job 159435934445 |
| windows-physics (A) | windows-2025-vs2026, image 20261213.340.1 | success | job 159436112933: PhysX 17-fixture suite, `run.py`, Relay export, packages |
| windows-physics (B) | same image | success | job 159436112800 |
| desktop-smoke ubuntu-24.04 x86_64 | ubuntu-24.04 | success | job 159436112859 |
| desktop-smoke macos-15 arm64 | macos-15 | cancelled | job 159436112962: runner never acquired |
| desktop-smoke macos-15-intel x86_64 | macos-15-intel | cancelled | job 159436112989: runner never acquired |
| compare-unsigned | ubuntu-24.04 | failure | job 159456904012: 5 member differences (down from 10), cause found afterwards: `dotnet test` re-packing two packages; fixed at `835a726271` |

Later pushes (`b24aec39aa` stepping controls, `66e90451b0` break limits, `2711cb2bb1` nested SBOM records, `835a726271` test re-pack fix) each triggered a run; their conclusions are recorded below as they complete. macOS remains NOT TESTED on every run of this branch.

## Hosted run 51595246033 — source `835a726271`

ledger success (159470218561); windows-physics A success (159470415636) and B success (159470415743), each with the 19-fixture PhysX suite, `run.py`, Relay export and packaging; desktop-smoke ubuntu-24.04 success (159470415809); macos-15 arm64 cancelled (159470415661) and macos-15-intel cancelled (159470415671) before any step ran; compare-unsigned success (159491422866, 0 differences). Windows x64: PASS. Linux x86-64: PASS (build + Relay verification). macOS: NOT TESTED.
