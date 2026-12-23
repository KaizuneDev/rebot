# Redistribution review — blocked

- [x] Record vendored source roots, managed identities, SHA-256 hashes, static PhysX pin and notice. Preserve matching .NET runtime notices and engine copyright files. Inventory is not a legal clearance.
- [x] Check archive member identity, two packaging runs, and extracted editor and example. No PhysX GPU DLL, FreeGLUT samples or new media SDK intentionally included.
- [ ] Resolve fonts, linuxbsd_headers and misc individually. Compare each target link map, bundled fonts, icons, templates, codecs, static libraries and embedded notices with source versions and approved licenses. Inspect all component exceptions. No full patent or codec review.
- [ ] Complete NuGet notices, transitive and native runtime license review, especially Visual Studio interop file licenses and JetBrains third-party obligations. Pin all restore graphs and rescan build tools. Validate CycloneDX against the official schema and reconcile linked components, not just source folders.
- [ ] Two clean independent builds of one reviewed revision, full signed installer tests, platform CI, recovery and public download verification. Review exact final hashes separately before enabling any publication path.

`python misc/scripts/rebot_release_check.py --archives bin/RebotPrivateQA --release` currently exits nonzero by design. No bypass or automatic approval. Do not approve metadata merely to unblock a workflow.
