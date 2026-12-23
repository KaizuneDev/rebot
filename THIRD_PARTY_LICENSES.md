# Rebot dependency register

The inherited engine is MIT licensed. Preserve the complete [license](LICENSE.txt), [authors](AUTHORS.md), [third-party declarations](COPYRIGHT.txt), [vendor notes](thirdparty/README.md) and upstream file headers. The initial tree has 109 `Files:` blocks in the declarations; this number is not a count of independent libraries or proof of redistribution rights.

| Scope | Source of truth | Distribution decision |
| --- | --- | --- |
| Bundled code, fonts, assets and patches | `COPYRIGHT.txt`, individual vendor directories, module build flags | Keep notices and applicable license text for the artifacts actually shipped. Check optional components separately. |
| Existing managed SDK and assemblies | `modules/mono/` project metadata, package license expressions, resolved NuGet manifests and .NET runtime notices | No new third-party package reference. Audit transitive and platform runtime assets for each export; private build tools are not necessarily player dependencies. |
| Build tooling | [SCons 4.11.1](https://pypi.org/project/SCons/4.11.1/) MIT, local Python, MSVC, Windows SDK and .NET SDK | Build environment only. No new compiler, SDK or installer redistributed. |
| PhysX, GPU upscalers, native WebRTC, media decoders/encoders, training and inference runtimes | Not added | No approval implied. Pin version, source and checksum; verify plugins, optional GPU binaries and platform SDKs separately. |

Before merging a dependency: record exact artifact and provenance, SPDX expression and license files, build flags, linkage and transitive packages. Document notice, source, replacement/relinking, modification and redistribution obligations. Check territories and patents separately for codecs, and platform-store rules for runtime downloads. Test a build without the dependency. Generate the release inventory from actual binaries and packages, not just this index. Do not copy proprietary editor artwork or branding.

### Milestone 8 additions

No new middleware dependency. Original Rebot graphics, procedural audio, geometric scene and in-engine capture are part of this fork. The four private packages retain inherited copyright and include the MIT license. Windows local game staging copies the Microsoft.NETCore.App.Runtime.win-x64 license and third-party notices from the matching resolved runtime pack (10.0.16 on the validation machine). This does not complete the review of the managed editor tools, platform support libraries, optional dependencies or binary distribution. The private archives are not cleared for publication.
