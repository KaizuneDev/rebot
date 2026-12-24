# Final stage baseline | 24 December 2026

Initial checkout and remote feature/production-tools both `dd0b46045fb11088e264677be2e55e2f4be51beb`; origin https://github.com/KaizuneDev/rebot; clean working tree. No RC or stable tag observed. Four local unsigned private development ZIPs in bin/RebotClosurePackages matched the earlier hash list. The unmodified historical release manifest describes an earlier package set, not a candidate.

[Rebot validation 51461439724](https://github.com/KaizuneDev/rebot/actions/runs/51461439724) failed. Hosted job data and check annotations supersede earlier queued statuses:

| Job | Result |
|---|---|
| 159027530730 | Source ledger passed. |
| 159027726321 and 159027726322 | Independent Windows B and A passed: PhysX build, SCons editor and runtime, glue, managed tools, generator tests, server scenes, export and private packaging. Release approval was not run. |
| 159027726243 | Ubuntu GCC compilation failed in project_hub.cpp and hub_downloads.h: callable_mp undeclared. The defining header is core/object/callable_mp.h. The SCU Windows build masked missing direct includes. This is a source defect, not a Vulkan or PhysX linking error. |
| 159027726244 / 159027726309 | Intel and ARM macOS cancelled before assignment; no build. |
| 159046394477 | Unsigned comparison failed, exit 1. Distinct evidence archive hashes are not proof of specific executable differences. |

The job log endpoint returned 403, artifact downloads 401 without an authenticated Actions reader. Upstream workflow 51461439775 passed static checks but reported multiple editor build failures including Linux Mono, Windows clang-cl and Android. Rebot workflow is the focused validation path. The initial PhysX test suite covers 14 scene runs; the retained backend has no distance/break parameters in the standard scene interface and partial D6 drives. No non-Windows PhysX recipe exists in the module yet.

Order: repair direct includes and exercise actual solver extensions; request real CI and investigate hash differences using read-only same-repository evidence; inventory exact private packages and protected trust prerequisites; check independent build outputs; run isolated extraction, rollback and sustained-runtime checks. Withhold candidate and stable tags until all mandatory gates pass. Requirements outside the checkout include protected signing runners and approvals, a trusted timestamped Windows identity, Apple Developer ID and notary profile, independent legal sign-off on the exact bundle, clean target machines and Actions capacity.
