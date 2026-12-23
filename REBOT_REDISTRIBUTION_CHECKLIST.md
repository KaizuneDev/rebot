# Redistribution review — blocked

- [x] Record vendored source roots, managed identities, SHA-256 hashes, static PhysX pin and notice. Preserve matching .NET runtime notices and engine copyright files. Inventory is not a legal clearance.
- [x] Check archive member identity, two packaging runs, and extracted editor and example. No PhysX GPU DLL, FreeGLUT samples or new media SDK intentionally included.
- [x] Identify fonts, linuxbsd_headers and misc individually (42 nested records; not legal approval).
- [ ] Compare each target link map, bundled fonts, icons, templates, codecs, static libraries and embedded notices with source versions and approved licenses. Inspect all component exceptions. No full patent or codec review.
- [ ] Complete NuGet notices, transitive and native runtime license review, especially Visual Studio interop file licenses and JetBrains third-party obligations. Pin all restore graphs and rescan build tools. Reconcile linked components, not just source folders.
- [x] Validate the 434-record private closure SBOM against CycloneDX 1.6.
- [ ] Two clean independent builds of one reviewed revision, full signed installer tests, platform CI, recovery and public download verification. Review exact final hashes separately before enabling any publication path.

`python misc/scripts/rebot_release_check.py --archives bin/RebotClosurePackages --release` currently exits nonzero by design. No bypass or automatic approval. Do not approve metadata merely to unblock a workflow.
