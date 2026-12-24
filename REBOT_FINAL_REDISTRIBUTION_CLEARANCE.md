# Redistribution clearance | BLOCKED

The exact 17.8.37221 LICENSE.txt files from NuGet envdte and Microsoft.VisualStudio.Interop restrict use to specific Visual Studio products and prohibit combining the components with applications for others. No separate redistribution grant established. The previous private editor contained the bridge and is rejected by the new verifier. The new editor excludes both binaries and the entire optional automation launcher. Neither binary nor a managed dependency reference was observed after repacking. Source builds retain the bridge. Do not redistribute the old QA editor.

The private packager also requires the original, hash-pinned notice files of JetBrains.Lifetimes, JetBrains.RdFramework, Roslyn Common and CSharp, SolutionPersistence and Newtonsoft.Json. Do not remove the separate engine, font, PhysX, vendor copyright or Microsoft runtime notices. Audit the new exact artifacts with `python misc/scripts/rebot_release_check.py --archives bin/RebotFinalStageQA --release`. Local structural verification returned 0 (437 components); public gate returned 1 for lack of independent approval. No approved digest list was fabricated.

Still required: independently reviewed native linker maps, embedded dependency and art/codec rights, Apache/MIT/BSD and any source/relinking obligations by exact revision, transitive managed and platform review, sealed release revision and verified final bytes. The source directory lock and SPDX inventory do not grant redistribution rights. No assets cleared for publication.

## Link integration rescan — BLOCKED

Private package scan: zero unresolved vendor roots, 447 archive/component records. Release mode explicitly rejected the set: `Blocked: no reviewed redistribution approval for these exact bytes`. Four archive hashes are in the final inventory. No approved list was changed. PhysX CPU notice matched upstream after whitespace normalization. Unreviewed transitive, static, platform and content rights remain blocked. Root SPDX covers private QA only.

## GameObject build — BLOCKED

Release mode of rebot_release_check.py exited 1: “Blocked: no reviewed redistribution approval for these exact bytes”. Private structural mode exited 0. Updated SPDX, engine notice and inventory do not clear NOASSERTION records. Do not distribute the editor, SDK, runtime or game archives.
