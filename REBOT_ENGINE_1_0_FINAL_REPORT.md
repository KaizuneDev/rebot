# Rebot Engine 1.0 — final gate report: BLOCKED

Branch feature/production-tools. Initial 08e9694588. CPU integration 1bf8067da0; tests c2cc35eefc; managed showcase and verification 769b6587c74d9513ce6f021421707817f2027b52; packaging/CI source 9325503040. No RC, release tag, hosted run, upload or GitHub release URL. Compiled snapshots are incremental, not traceable to one clean source revision. See REBOT_RELEASE_MANIFEST.json for the embedded IDs, toolchain, time and dependencies. Local evidence directory: bin/release-check-9u8n9t9f. Do not publish these binaries.

| Gate | Decision | Evidence / next work |
|---|---|---|
| Native editor | PASS incremental | native2.log, 65.63 s; template.log 52.70 s, Windows x64 Mono, no optimization |
| Managed SDK | PASS baseline / not clean rebuilt | Four dev.8 packages verified; earlier 44 generator tests. Fresh Relay compile and locked restore succeeded. |
| Windows standalone | PASS | export.log, extracted-player.log: self-contained game responded to runtime checks, 4 actors, 91 solver steps and 31 contact points. |
| GPU compute and indirect | PASS tested device | RTX 4060 Laptop Vulkan; 3 readbacks, 1765/4096 visible. |
| PNG queue | PASS tested sequence | 96 images via dock; 8 images in each process, frames 47/48 byte-identical on repeated camera jobs. |
| Inspector | PASS fixture | Pulse 3.5 persisted through save/load after undo/redo; graph and references exercised. |
| Existing physics | PASS fixtures | matrix2.log and installed.log. Native 2D ray, floor, jump passed. |
| Native PhysX | PARTIAL | Real opt-in solver; retained areas and direct queries, pin-only joint mapping. See REBOT_PHYSICS.md. |
| PhysX regression | PASS targeted | Six processes including both existing solvers. Real actor/contact counts required, no fallback accepted. |
| Windows validation | PARTIAL | Local archive extraction and startup; installer, missing DLL, recovery, unsupported devices, clean PC remain. |
| Linux/macOS | EXCLUDED | CI definitions only; no native results or distribution. |
| Redistribution | BLOCKED | The strict audit rejected fonts, linuxbsd_headers and misc. Review managed licenses, notices and embedded dependencies. |
| SBOM / notices | PARTIAL | CycloneDX 1.6 JSON, 361 file entries and 22 library entries. Not full link or licensing clearance. |
| Reproducibility | PARTIAL | Two byte-matching archive sets from one input tree, not two clean builds. |
| SHA-256 | PASS | Member hashes checked, archive digests recomputed independently. |
| Signatures | BLOCKED | Windows executable status NotSigned, no authorized signing service, Apple identity or notarization credentials configured. |
| Provenance | PARTIAL | Local manifest, no signed GitHub attestation. |
| RC | BLOCKED | No release-qualified build. |
| GitHub release | NOT PUBLISHED | Gates failed. No push, tag or upload. |

## Engineering findings

The server uses the actual PhysX CPU SDK, rigid actors, compound primitives, convex and static triangle cooking, filtered contacts and a spherical constraint for pins. Standard PhysicsServer3D registration, RID management and query infrastructure remain. The stress test caught non-finite state with swept CCD. The shipped QA variant uses speculative CCD and a finite-state guard. Sphere resting heights were 0.400 m (PhysX), 0.390 (GodotPhysics3D) and 0.380 (Jolt). Each produced one contact and both area transitions. At 250 m/s the retest stopped the sphere near 0.50 m. Explicit wake is used after pin removal. Two rounds of scene teardown and recreation ran per solver. The measured 510-tick fixture clocks were 44,182 us, 44,134 us and 143,604 us respectively. Single short runs, not throughput guarantees.

NuGet vulnerability lookup included transitive dependencies for Relay and GodotTools; neither reported a known advisory using the available feeds. That is not a full supply-chain review. Rebot validation workflow created but not dispatched; runner availability, Linux/macOS standalone export, full locks, hosted permissions, signing and attestations still need validation. Do not sign or tag before clean rebuilds, independent review and RC tests.

## Private archives in bin/RebotPrivateQA

```text
8e3dae2fd00d06b143f2d5c7913a58177a5b3eb431746b56d5e0cb21ea48e8eb  Rebot-Editor-win64-1.0.0-dev.8.zip
a0594970494d4a8c1c892ba74bdca46ddfc539a521fcdacf9bc2f8ce56ab4fd5  Rebot-Relay-win64-1.0.0-dev.8.zip
0d559375e7d2a42be4bd29b286779165cfcc3bf79f968b1b73182d2612cb7244  Rebot-Runtime-win64-1.0.0-dev.8.zip
9b7f15e120cbf91134326ee0bc5e462e0e84b5ee90110464178f7808e3c19c31  Rebot-SDK-1.0.0-dev.8.zip
```
