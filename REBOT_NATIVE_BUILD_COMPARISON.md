# Independent Windows comparison | FAIL

Source `dd0b46045fb11088e264677be2e55e2f4be51beb`. GitHub run 51461439724. Distinct hosted runners `GitHub Actions 1000000039` (A, 159027726322) and `GitHub Actions 1000000038` (B, 159027726321). Independent fresh checkouts and build trees, no workflow cache restore or artifact transfer between builds. Shared hosted image/tool caches cannot be ruled out. Both completed PhysX, native editor/template, glue, managed builds, tests, export and private packaging. Comparison job 159046394477 exited 1. Retrieved the following individual archive hashes via same-repository evidence job 159315673627 (prior evidence artifacts 17717904969 and 17719655588), not hashes of the outer evidence ZIPs.

```text
evidence-A Rebot-Editor-win64-1.0.0-dev.8.zip d5fb3a991f03bd5671dd2b0c4ca3c799a504b6ac56201722366bcfa61d27b154
evidence-A Rebot-Relay-win64-1.0.0-dev.8.zip 8e349ded64f7c3cbf6a81430551d8b09c53819b7b707404770a4d4030b84944a
evidence-A Rebot-Runtime-win64-1.0.0-dev.8.zip 34b7841d5379400ffc56785e675516cb620a816b9bac597130113cb3340d008f
evidence-A Rebot-SDK-1.0.0-dev.8.zip 9ed94f8553e1074fdf26fef092081f916c01d47b3ab061f5427a2e6b308d82a9
evidence-B Rebot-Editor-win64-1.0.0-dev.8.zip e8329d4500300f69fd8d49a90c2502735848e357ee87d4856cc7fc996fbc226c
evidence-B Rebot-Relay-win64-1.0.0-dev.8.zip 3fc0c9736cabd16f3f6cbba201ab605c32a04b46acc1f478f1f52d3dc1e2637a
evidence-B Rebot-Runtime-win64-1.0.0-dev.8.zip 81dc606a41bdb96f72baf914de97b57107e22b8cecd11586657a75071e9d903a
evidence-B Rebot-SDK-1.0.0-dev.8.zip 59d0fb88c2bc2c3d436754ff0f3319e92c2dadc91f66b762f3be27a29924db95
```

All four archive pairs differ. No installer was produced. The original diff step stopped on unequal member maps. No reliable per-byte attribution yet: neither PE timestamps nor nested NuGet metadata can be asserted as the sole cause. The evidence endpoint returned only the first annotations. No raw binary was uploaded. Do not normalize away discrepancies. The new comparison retains the complete per-member and per-archive delta and exits nonzero on any difference. Tested with equal inputs and a single deliberate member-hash mismatch; returned 0 and 1 respectively.

Original recipe: windows-2025-vs2026; Python 3.14.0, SCons 4.11.1, dotnet setup 10.0.100, pinned PhysX 176bc52d9605cedf79a5631ca42a42716f5f6d9d. `misc/scripts/build_physx.ps1`, then `scons platform=windows arch=x86_64 module_mono_enabled=yes optimize=none debug_symbols=no d3d12=no angle=no accesskit=no scu_build=yes scu_limit=8 -j4 target=<editor|template_release>`, generate glue, build assemblies, verify_relay --physx --export-to, package_rebot_preview. Runner image/compiler patch and resolved SDK were not fully pinned. New run 51548870070 at `cab7ac004c610a922ca806a65de451d3ba39d64c` adds /Brepro and records selected image details. It predates later interop exclusions. No successful clean full comparison of a distributable revision. See https://reproducible-builds.org/docs/getting-started/ .

## Hosted follow-up — FAIL

[51552154949](https://github.com/KaizuneDev/rebot/actions/runs/51552154949), revision `ea825173855ba3bf31917d04fd9be15526dbab51`, independent A and B jobs 159326781867 and 159326781732 succeeded. Job 159342846694 still failed. The comparator reported ten differing member paths, not eighteen. The four NuGet packages occur twice, in the editor feed and standalone SDK. Two more differences are the Relay resource pack and dependency manifest. The runtime ZIP was not listed among changed archives. Findings apply only to this run. Each side reported 384 file records. No discarded mismatches or rewritten ZIPs.

Local editor feed ZIP entries use wall-clock dates (e.g. 2026-12-24 11:28:12 on the first Engine package entry). That is one concrete nondeterminism risk, not proof that only timestamps changed on CI. Obtain the full paired unsigned payloads to separate package content, compression, generated metadata and managed dependency digests. No complete member-level explanation of the original 18 or independent reproducibility claim. New pair requested in run 51566221931. Machine-readable transcription of the check annotations (only the hash pairs actually exposed):

```json
{
  "run": 51552154949,
  "revision": "ea825173855ba3bf31917d04fd9be15526dbab51",
  "job": 159342846694,
  "status": "FAIL",
  "changed_members": [
    "Rebot-Editor-win64-1.0.0-dev.8.zip/bin/GodotSharp/Tools/nupkgs/Rebot.Editor.1.0.0-dev.8.nupkg",
    "Rebot-Editor-win64-1.0.0-dev.8.zip/bin/GodotSharp/Tools/nupkgs/Rebot.Engine.1.0.0-dev.8.nupkg",
    "Rebot-Editor-win64-1.0.0-dev.8.zip/bin/GodotSharp/Tools/nupkgs/Rebot.Generators.1.0.0-dev.8.nupkg",
    "Rebot-Editor-win64-1.0.0-dev.8.zip/bin/GodotSharp/Tools/nupkgs/Rebot.SDK.1.0.0-dev.8.nupkg",
    "Rebot-Relay-win64-1.0.0-dev.8.zip/Relay.pck",
    "Rebot-Relay-win64-1.0.0-dev.8.zip/data_Relay_windows_x86_64/Relay.deps.json",
    "Rebot-SDK-1.0.0-dev.8.zip/Rebot.Editor.1.0.0-dev.8.nupkg",
    "Rebot-SDK-1.0.0-dev.8.zip/Rebot.Engine.1.0.0-dev.8.nupkg",
    "Rebot-SDK-1.0.0-dev.8.zip/Rebot.Generators.1.0.0-dev.8.nupkg",
    "Rebot-SDK-1.0.0-dev.8.zip/Rebot.SDK.1.0.0-dev.8.nupkg"
  ],
  "published_hash_pairs_only": [
    {
      "A": "23f70618acaf5288bfa8c7dbd3acf2cf7491f143dcab1e13e09fe8019e3c21ba",
      "B": "4b2c735bb675725b03929b7074a26ee3c8c883d75bf447edbb353af0f598b921",
      "category": "member",
      "name": "Rebot-Editor-win64-1.0.0-dev.8.zip/bin/GodotSharp/Tools/nupkgs/Rebot.Engine.1.0.0-dev.8.nupkg"
    },
    {
      "A": "77a1f8160620396238675bf1f3e7c915e986acb3784f75f0916f98a1052ccdac",
      "B": "3b406b65ac4d243e2216c63901754b372d9bc5b9b64486a180146ad7fdc922f7",
      "category": "member",
      "name": "Rebot-Editor-win64-1.0.0-dev.8.zip/bin/GodotSharp/Tools/nupkgs/Rebot.Editor.1.0.0-dev.8.nupkg"
    },
    {
      "A": "1fe80d5f89d3989d7c6c184c6e1395af50f1f6830ae73fc2a7b4b4cf88b2a658",
      "B": "4fd52cb7caf8a7a2a7b4c8b0dca8c72e2f58b0e5e3e61af0525d6a9ab4f45cc8",
      "category": "archive",
      "name": "Rebot-SDK-1.0.0-dev.8.zip"
    },
    {
      "A": "5e0c10373260dd412e610afcc918eb9052d12bf31f3648009a93bf0bfd78a3f6",
      "B": "0804e77d655d43bec63a716ce93621d60ac98f97abd7b100c55379b10d959e9b",
      "category": "archive",
      "name": "Rebot-Relay-win64-1.0.0-dev.8.zip"
    },
    {
      "A": "ed46b9a6070e39ad4031219282895e0edc382aeee80bde8d029db941b26fcd9a",
      "B": "b2371b278a8db2b4cc6336b329ddcb456f8fbcdde810812639ce7dc441578252",
      "category": "archive",
      "name": "Rebot-Editor-win64-1.0.0-dev.8.zip"
    }
  ]
}
```

## GameObject checkpoint

A/B requested on hosted run 51570645108; comparison BLOCKED pending both. Local editor and template are different targets in the same working tree, not an independent reproduction. No new claim about prior 18 differing occurrences. Last confirmed comparison remains FAIL.

## Root causes of the ten member differences — fixed at `4400ae66831dbeac261a137cef375a52280dea25`

Hosted run 51570645108 (source `74330a64be`) ended like the three runs before it: `compare-unsigned` FAIL, ten differing member occurrences, all managed packaging — `Rebot.Editor/Engine/Generators/SDK.1.0.0-dev.8.nupkg` inside both `Rebot-Editor-win64` and `Rebot-SDK` archives, `Relay.deps.json` and `Relay.pck` inside `Rebot-Relay-win64`. Native binaries matched. Causes were isolated on this machine, each with a byte-level diff, and fixed at the origin:

| Member | Cause | Where | Fix | Local verification |
|---|---|---|---|---|
| `*.nupkg` (4, in 2 archives) | NuGet stamps every zip member with the pack time (`.rels`, `.nuspec`, `psmdcp`, `[Content_Types].xml`) or the source file mtime (`LICENSE.txt`, `README.md`, `.dll`, `.xml`); contents, order and compression were identical (same CRC-32 per member) | `modules/mono/build_scripts/build_assemblies.py` | `normalize_packages`: after the three solutions build, rewrite only the DOS time/date fields of each local and central header to `SOURCE_DATE_EPOCH` (2 s resolution, UTC), host byte and external attributes to 0, compressed streams untouched | Two consecutive managed builds: 8/8 packages byte-identical (`Rebot.SDK` `f40a0fbd…`, `Rebot.Engine` `56e9daec…`, `Rebot.Editor` `1f588308…`, `Rebot.Generators` `cfa7f069…`) |
| `Relay.deps.json` | Records the SHA-512 of each restored package, so it followed the nupkg bytes | consumer | Fixed by the row above; the restore must come from the normalized feed (a package root that already holds the old bytes keeps the old hash, so the QA clears `rebot.*` from it) | `rebot_export_twice.py`: identical in both exports |
| `Relay.pck` | 3 of 31 pack entries differed: the exported `.scn` of `Relay.tscn`, `SignalRun.tscn`, `BenchmarkLab.tscn`. Byte diff: only the `node_ids` array (7 × 4 bytes for SignalRun). `editor/export/editor_export_platform.cpp` repacks every scene (`s->pack(node)`); `scene/resources/packed_scene.cpp` `_parse_node` draws a random id from `ResourceUID::create_id()` for every node without one; the Relay scenes carried no `unique_id` | scene sources | `misc/scripts/rebot_scene_ids.py assign` wrote a deterministic id (SHA-256 of scene path, node name, parent) into each of the 34 `[node …]` headers; `check` mode in the ledger job fails on any example or test scene without ids | `rebot_export_twice.py`: two isolated exports, separate package roots, 194 player files, 0 differences (`bin/object-qa-_qmf1dj2/export-twice.json`) |

Rejected approach, recorded so it is not retried: recompressing nupkg members with Python's `zipfile` produced identical CRCs but different streams between the bundled Python 3.13 (zlib 1.3.1) and the repository `.venv` Python 3.14 (zlib-ng). Patching headers in place avoids any dependence on the deflate implementation.

Intentional nondeterminism that remains: none known for the compared archives. Status of the hosted comparison stays FAIL until a run at or after `4400ae6683` completes with `compare-unsigned` success; this section is local evidence only.

## Hosted run 51584948293 — source `a4f7479be9`, first run with the fixes

`compare-unsigned` (job 159456904012) still FAIL, but the ten member differences became five:

| Member | Before (51570645108) | After | Reading |
|---|---|---|---|
| `Relay.pck` | differs | identical | persisted node ids removed the random repack ids |
| `Rebot.SDK.*.nupkg` (2 archives) | differs | identical | timestamp normalization; package has no compiled code |
| `Rebot.Editor.*.nupkg` (2 archives) | differs | identical | timestamp normalization; `GodotSharpEditor.dll` compiles identically on both runners |
| `Rebot.Engine.*.nupkg` (2 archives) | differs | differs | contains `GodotSharp.dll` + `GodotSharp.xml` |
| `Rebot.Generators.*.nupkg` (2 archives) | differs | differs | contains `Godot.SourceGenerators.dll` |
| `Relay.deps.json` | differs | differs | records the SHA-512 of the two packages above |

Both replicas ran on image 20261213.340.1 (VC 14.52.37025, Kits 10.0.26100.0, Python 3.14.0, .NET SDK 11.0.101). Native binaries, the pck and the two packages without compiled code are identical, so the remaining divergence is inside two managed compilations. Local evidence at `66e90451b0` that rules out the obvious causes: two clean managed builds (bin/obj removed, build server stopped) give 4/4 identical packages; the C# glue generated by two separate editor processes is identical in all 1,123 files; the normalization is idempotent. What the hosted evidence cannot yet show is *which* inner file of those packages differs, because only checksums leave the runners by design. `rebot_release_check.py --write-sbom` therefore now records every member inside each `.nupkg` (74 records on the local set) and, for `.dll` members, the PE `TimeDateStamp` and size — Roslyn derives the stamp from the compilation hash, so the next A/B run distinguishes "different compilation inputs" from "same compilation, different bytes". Status: FAIL, cause narrowed, not yet explained.

### Cause of the remaining five — found and fixed

`Godot.SourceGenerators.Tests.csproj` references `GodotSharp.csproj` and `Godot.SourceGenerators.csproj`. In the hosted job, `dotnet test` runs after `build_assemblies.py`; building the test project rebuilds those two projects, and `GeneratePackageOnBuild` re-packs `Rebot.Engine` and `Rebot.Generators` into `bin/GodotSharp/Tools/nupkgs` with the test-time clock, after the normalization already ran. `Rebot.Editor` is not referenced by the tests and stayed identical, which is exactly the pattern of run 51584948293. Reproduced locally: after normalization, `dotnet test … -c Release` rewrote both packages (members stamped 14:26:04) and left `Rebot.Editor` untouched; with `-p:GeneratePackageOnBuild=false` and the two projects forced to rebuild (`obj` removed), all three packages kept their bytes. The workflow now passes that flag. Local two-clean-build evidence (4/4 identical) was blind to this because the local QA never ran the test project.

## Hosted run 51595246033 — source `835a7262711c4ca2292f8ed963b45b000a567211` — PASS

`compare-unsigned` job 159491422866 (2026-12-24T14:09:46Z to 14:10:07Z): **0 differences**. Replica A (job 159470415636) and replica B (job 159470415743), each a clean checkout on a separate `windows-2025-vs2026` runner (image 20261213.340.1), produced the same four archives (archive map SHA-256 `9d5449468db9ad441c8a93437601f2553757913c6606acf6982f81cb27daff59`) and the same 463 member records including every file inside the four NuGet packages (member map SHA-256 `536d5e212c35dc754e66da2006458a35c63c978f4bf8f26aa8bb3fe143ed53cb`). Nothing was suppressed: the comparison still covers all members, now one level deeper than before.

Causes closed in this series, each with its own evidence above: NuGet member timestamps (`4400ae6683`), random scene node ids on export repack (`4400ae6683`), and the source-generator test build re-packing two packages after normalization (`835a726271`). The last native-only run of the earlier history already matched; this is the first run on this branch where managed packages, the player data and the deps manifest match too.
