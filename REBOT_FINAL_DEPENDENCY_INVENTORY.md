# Exact local pre-release audit | NOT approved

Binary build `cab7ac004c610a922ca806a65de451d3ba39d64c` plus updated editor tools and private packaging `f8aab9e6af285afbd08ea452875e4dd82582ea2b`. No final or RC package exists. All inputs below refer only to bin/RebotFinalStageQA. SPDX 2.3 inventory SHA256 `3b2e2c99e130d765ed817a1b4ef1ff24c2caaaa52faa82e4ba268d03e6a7d6de` validated against https://raw.githubusercontent.com/spdx/spdx-spec/v2.3/schemas/spdx-schema.json. Four archive records, 376 ordinary member occurrences, 74 nested NuGet member occurrences. File SHA1 and SHA256 plus archive verification codes. NOASSERTION is not permission.

```text
061dc03e7519fe7d88fe85e5a82b330f8789800bfa5295716829334e56785d40  Rebot-Editor-win64-1.0.0-dev.8.zip
d13fdd3d56dfbfd96f16887eaffc0fe8377595eb287a93639d4b4ffce74958f6  Rebot-Relay-win64-1.0.0-dev.8.zip
341e539d43a3d7d4ef249fbda4a3f16c537904664ef6734e813ae0ed1a47cc16  Rebot-Runtime-win64-1.0.0-dev.8.zip
c9d6e589bcc2a274978b266a557ad7d5b56317eeb7fe398d0f7c8279e105ec2f  Rebot-SDK-1.0.0-dev.8.zip
```

244 PE member occurrences outside SDK containers verified against extracted bytes, 222 hash matches to isolated runtime/NuGet package contents including createdump. Remaining native/editor-owned binaries require signed build provenance. See REBOT_DEPENDENCY_INVENTORY.md for the vendor roots, specific font versions, graphics, audio, codecs and static inputs. The old interop entries describe earlier builds and do not apply to this set. The six actual editor notices are content-pinned in package_rebot_preview.py. Header or source presence does not prove static inclusion.

| Current managed package / origin | Declared license |
|---|---|
| [JetBrains.Lifetimes 2024.3.0](https://www.nuget.org/packages/JetBrains.Lifetimes/2024.3.0) | Apache-2.0 |
| [JetBrains.RdFramework 2024.3.0](https://www.nuget.org/packages/JetBrains.RdFramework/2024.3.0) | Apache-2.0 |
| [JetBrains.Rider.PathLocator 1.0.12](https://www.nuget.org/packages/JetBrains.Rider.PathLocator/1.0.12) | Apache-2.0 |
| [Microsoft.Build.Locator 1.6.10](https://www.nuget.org/packages/Microsoft.Build.Locator/1.6.10) | MIT |
| [Microsoft.CodeAnalysis.CSharp 4.11.0](https://www.nuget.org/packages/Microsoft.CodeAnalysis.CSharp/4.11.0) | MIT |
| [Microsoft.CodeAnalysis.Common 4.11.0](https://www.nuget.org/packages/Microsoft.CodeAnalysis.Common/4.11.0) | MIT |
| [Microsoft.VisualStudio.SolutionPersistence 1.0.52](https://www.nuget.org/packages/Microsoft.VisualStudio.SolutionPersistence/1.0.52) | MIT |
| [Newtonsoft.Json 13.0.1](https://www.nuget.org/packages/Newtonsoft.Json/13.0.1) | MIT |
| [NuGet.Frameworks 6.12.1](https://www.nuget.org/packages/NuGet.Frameworks/6.12.1) | Apache-2.0 |

Local Rebot.Engine, Rebot.SDK, Rebot.Generators and Rebot.Editor are development 1.0.0-dev.8 packages. Microsoft.NETCore.App.Runtime.win-x64 10.0.16 accompanies Relay with its matching LICENSE.TXT and THIRD-PARTY-NOTICES.TXT. Internal tools and the Relay assembly are local products; source snapshots, editor assets and embedded SDK members are separately enumerated, not independently licensed by this report.

## Link integration QA snapshot (supersedes previous local archive hashes)

Private `physx-advanced-qdcbomfe/qa` in bin. Engineering source `afa47cc6286c12009f713807c2a66a029a20b29c`, parent hash embedded during precommit test, notice updates applied at packaging. Four archive SHA256 and CRC checks passed. Root SPDX now enumerates 460 file entries and four packages, SHA256 `856dd780095c47919139d10cf1d9f2137ca4d6da05a5b284cc1166828632ea53`. Machine-generated file identities, not rights determinations. No new SDK library or proprietary binary dependency. Original SPDX retained in Git history.

```text
ff6f78ee0b80c607f15621265e9de6700392e614d1c7a840f7e41dbf029b2ff3  Rebot-Editor-win64-1.0.0-dev.8.zip
4fada3cac1dea81b283e841cb34c3715fee15c00de7174d63654f5601f6c6be6  Rebot-Relay-win64-1.0.0-dev.8.zip
61b40f85421d3bd265243e7e7cb96a4e48bccec55efcac0a30c915cb35309fd1  Rebot-Runtime-win64-1.0.0-dev.8.zip
524ece4e4a70376962fe0f3f88517d0f100d28ed6e6483c5fc2a729f0602c3a1  Rebot-SDK-1.0.0-dev.8.zip
```

## GameObject private build — supersedes prior QA inventory

Working-tree builds before commits ddeb6ab32c07fdd4323573e0ec423dcd60c14c3c / 205b53f134b3a180fe3d3afcb23eaa0203e7e623, packaging checkpoint 74330a64be2c5b6d6e72f1f7bdc76862a4f51198 with updated notices. Root SPDX SHA256 `61be8117a7900fc630ab8ddf30e5956d61656c177e8a20398c089dead9c8e8a0`; 4 archives, 462 file entries. Structural scanner: 449 records, no unresolved vendor roots. Independent local SHA256 comparison against SPDX and CRC scan of each outer ZIP succeeded. Not independent builds. Scratch folder: bin/object-qa-_qmf1dj2/qa. Not public downloads.

```text
56e82ca30d909b0918c97de8bf03bf9eb89f2c7753d4a85a3688a475b415c332  Rebot-Editor-win64-1.0.0-dev.8.zip
c3885ec6f10bbb984e3bf7cb119c495617e25b42353ce669eb48c9d25e82ac88  Rebot-Relay-win64-1.0.0-dev.8.zip
b97aa4942995922019e06f796e17c786e4d6106ba6f6b774984212317aba3f9a  Rebot-Runtime-win64-1.0.0-dev.8.zip
2c23b3f037015a95f91960b5b894f331a7ee6b657cf68cf1a1698b440b7d2708  Rebot-SDK-1.0.0-dev.8.zip
```
