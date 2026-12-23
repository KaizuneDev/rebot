# Redistribution decision: BLOCKED

No binaries approved for public distribution. Do not replace the digest approval with a developer-generated allow-list. A new dependency, new notice or any changed archive invalidates approval. See REBOT_DEPENDENCY_INVENTORY.md and misc/scripts/rebot_sources.lock.json.

| Evidence | Obligations / decision |
|---|---|
| fonts: original font licenses under thirdparty/fonts, 16 entries | Droid Apache 2.0: preserve license, modification and any notice requirements. OFL fonts: retain attribution and full terms, check reserved names and modified conversions, no standalone font sale. Verify each script face against its matching upstream copyright before publication. |
| linuxbsd_headers: 10 families, platform-specific | Not an approved Linux binary. Review included inlines, generated headers, LGPL linking/source and relinking obligations, AFL conditions, fontconfig and X.Org notices for the actual target. Do not infer shared library clearance from these headers. |
| misc: 16 separate entries | Preserve each MIT/BSD copyright, disclaimers and non-endorsement where applicable; Apache terms and change notices; document license choice for dual-licensed code. yuv2rgb header says BSD without full conditions: reconcile with the original archive, not just the directory label. Recheck NVAPI extract against R525, and individual file modifications. |
| CPU PhysX 5.7.0 | BSD-3-Clause notice for the pinned source in THIRD_PARTY_NOTICES.txt. No CUDA, GPU binaries, drivers or sample DLLs approved. Review linked objects separately. |
| Tools and runtime | Validate NuGet transitive packages, file-based Visual Studio interop terms, Microsoft runtime redistribution list and notices, actual linked objects, codec patents, artwork and modified fonts. Keep Microsoft runtime notices and complete per-path copyright ledger with each package. |

Required next evidence: final linker maps and load inventory on each target, per-component review against authoritative licensed revisions, approved notice bundle, explicit digest approval reviewed independently of the build. No Linux or Apple redistribution evidence. The private preview packager is not a release packager. The release verifier rejects missing approval even if its metadata checks pass.
