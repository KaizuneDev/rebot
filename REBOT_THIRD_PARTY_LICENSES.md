# Third-party evidence | redistribution blocked pending review

Keep [engine license](LICENSE.txt), [authors](AUTHORS.md), [per-path declarations](COPYRIGHT.txt), [upstream versions](thirdparty/README.md) and [existing decisions](THIRD_PARTY_LICENSES.md). No new binary dependency was added by this change. The QA inventory is JSON, not a certified SPDX document. See [export](REBOT_EXPORT.md) to produce and verify it.

The source inventory records 69 thirdparty directories, not 69 linked libraries. It carries declared versions and license labels where the upstream files provide them. The earlier root-only inventory left three aggregate directories unresolved. See REBOT_DEPENDENCY_INVENTORY.md for the 42 individual entries and REBOT_REDISTRIBUTION_CLEARANCE.md for outstanding review. Nested paths and individual exceptions matter. For example Jolt 5.6.0 has an Expat declaration; Vulkan headers report SDK 1.4.335.0 with Apache-2.0 and Expat path labels. Never assign one blanket license to every file in either distribution.

Windows QA uses the Microsoft.NETCore.App win-x64 10.0.16 runtime pack. Retain its matching LICENSE.TXT and THIRD-PARTY-NOTICES.TXT; the existing packaging tool expects the pack directory. The manifest checks four branded NuGet identities, package CRCs and notice presence, and lists runtime dependency identities. This is not verification of all transitive editor tools, link maps, trademark rights or codec patents. The original preview did not include PhysX. See the new CPU build addendum below. Do not publish until the actual target binaries, notices and commercial redistribution terms are reviewed.

## Private QA CPU build addendum

PhysX 5.7.0 source, pinned [upstream license](https://github.com/NVIDIA-Omniverse/PhysX/blob/176bc52d9605cedf79a5631ca42a42716f5f6d9d/LICENSE.md): BSD-3-Clause, retain copyright, conditions and disclaimer for source, reproduce in accompanying binary documentation, no endorsement. Exact notice in THIRD_PARTY_NOTICES.txt. Six static CPU libraries built: PhysX, Common, Foundation, Extensions, Cooking, PvdSDK. GPU projects, sample FreeGLUT and PVD runtime application not built. Not clearance for GPU packs, driver binaries, bundled tools or every embedded third-party subcomponent.

Archive snapshot REBOT_SBOM.cdx.json covers 361 file occurrences and 22 library records. NuGet declarations include MIT (Roslyn, Build Locator, SolutionPersistence, Newtonsoft.Json and Rebot.Engine), Apache-2.0 (JetBrains packages and NuGet.Frameworks) and file-based Microsoft Visual Studio interop licenses. Retain required copyright and notice files, review individual EULAs, patent grants, static link maps and platform restrictions before distribution. The official schema has not been independently validated. Neither package metadata nor a vulnerability query confers redistribution rights. The archived version of this document predates this addendum. See REBOT_REDISTRIBUTION_CHECKLIST.md.

## Final-stage Windows packaging restriction

The earlier private ZIPs are quarantined. In both Microsoft.VisualStudio.Interop 17.8.37221 and envdte 17.8.37221, the actual LICENSE.txt limits use to the specified Visual Studio products and restricts combining the software with applications for others. No alternative grant was established. Exclude both DLLs and the optional automation launcher, including its dependency and runtime manifests. The editor keeps its other external editor options and detects the bridge only in builds where present. The release verifier rejects legacy files and dependency references. The third-party notices include the vendor texts from JetBrains.Lifetimes/RdFramework 2024.3.0, Newtonsoft.Json 13.0.1 and Microsoft.VisualStudio.SolutionPersistence 1.0.52. That is not blanket clearance for the remaining editor tooling or native link inputs. Preserve the earlier report as historical evidence only.

## PhysX link and telemetry audit

The fixed and distance constraints use the already linked PhysXExtensions. No change to the six static inputs. Checked the upstream tag and normalized 5.7.0 license text against THIRD_PARTY_NOTICES.txt. Build macros disable PVD and OmniPVD instrumentation despite the static PvdSDK dependency. No CUDA, Blast, GPU binary or external debugger is added or approved. A source grant does not establish clearance for separately packaged software.

## GameObject authoring snapshot

No new third-party package, static library or GPU binary was added to the build. Existing limitations on preview assemblies, native linking, codec and asset clearance still apply. Rebuild and review matching managed glue for the changed ClassDB surface.
