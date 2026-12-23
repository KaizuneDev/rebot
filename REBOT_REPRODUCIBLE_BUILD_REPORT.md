# Reproducibility evidence — full release NOT demonstrated

Managed-only trial: `git archive 226738169bd8ede8a7686610bc86359731d11360 examples/relay` extracted independently into two empty directories. Both used the same read-only input package set (copied into separate feeds), Windows x64, .NET SDK 11.0.101 targeting net10.0. Independent DOTNET_CLI_HOME, NUGET_PACKAGES, NUGET_HTTP_CACHE_PATH, output and intermediate folders; no shared generated game files. Each ran `dotnet build Relay.csproj -c Release --no-incremental -p:ContinuousIntegrationBuild=true -p:Deterministic=true -p:PathMap=<replica-root>=/_ -p:RestorePackagesWithLockFile=true`. Both succeeded with zero warnings/errors. Wall times reported by MSBuild: 17.37 and 15.62 s. The game output hashes matched without postprocessing:

| File | SHA-256, both A and B |
|---|---|
| examples/relay/packages.lock.json | `20da54ef19b4fb3716b62e051ba94a8ba6b0848a7423512b04797bdc98dbb39d` |
| examples/relay/.godot/mono/temp/bin/Release/GodotSharp.dll | `8a942ddba45f053f5448ca4ddc021c5ff0f2d3e792205a49a3a25652d05a1320` |
| examples/relay/.godot/mono/temp/bin/Release/Relay.dll | `1a891a51ca8fac48653a26bd5f20bfb3d349d7671b4152cf65977b087ec050a2` |
| examples/relay/.godot/mono/temp/bin/Release/Relay.pdb | `a7b33cbb0715417aef80781acfd8af1c31bc2da4a5c1a1b70b87b3db83c54aca` |

The two managed builds shared an OS and SDK installation; the SDK itself was not independently rebuilt. No claim about clean VM reproducibility. [Hosted validation](https://github.com/KaizuneDev/rebot/actions/runs/51458962608) launched Windows A and B at `1c4821855dcd64d1d1f6b1925662c471d02d575a`. Compare individual archive members and whole SHA256SUMS using compare-unsigned. No successful full comparison observed. Runner image revisions, Windows SDK/compiler, native PEs, runtime packs, generated source metadata and NuGet graphs still need controlled builds. No cause for a binary mismatch is asserted without two complete sets.

## Local QA inputs, not the two hosted builds

Windows static CPU, VS 14.5 toolset as reported by SCons, Windows SDK 10.0.28000.0, `REBOT_PHYSX=1`. Both targets used `scons platform=windows arch=x86_64 target=<editor|template_release> module_mono_enabled=yes optimize=none debug_symbols=no d3d12=no angle=no accesskit=no scu_build=yes scu_limit=8 -j7`. Incremental editor and template succeeded in 69.94 and 55.22 s. Built before the second solver commit was recorded: embedded Git ID 7b4deee3a, source including 9194c429fd. Not a clean release revision. QA packaged at `e08c927dc30012128ca509ad7b2a5d27dc3e9c34`. No normalization or signing after verification.

```text
bcd347a9e8ac8481299b8d97be63818f8dc4964269af2ae2bb517efa4ca8a956  Rebot-Editor-win64-1.0.0-dev.8.zip
ef1e271deb9cdb6b81e749661c894b9de6979106bf23c482087e3df769df97da  Rebot-Relay-win64-1.0.0-dev.8.zip
0e761bb6f277baf650a272ac021513813a980ca316bdca8cec996704041502a3  Rebot-Runtime-win64-1.0.0-dev.8.zip
c5f5a805083ad6490d7ba935b7d1f69bc36c25a4552c6570dd130e1a6ef797bb  Rebot-SDK-1.0.0-dev.8.zip
f34d24f7fb6583aa6d4a575851ee32dd35b9c9192932cb29e30d2829cfc2d33a  REBOT_SBOM.cdx.json
```
