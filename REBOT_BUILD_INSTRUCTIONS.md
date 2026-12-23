# Windows x64 development preview | build and test

**Not a release candidate.** Tested host: Windows x64, Visual Studio C++ toolset with Windows SDK, Python 3.14.11, SCons 4.11.1, .NET SDK 11.0.101 and .NET 10 runtime. `modules/mono/global.json` allows SDK roll-forward. Use an x64 MSVC installation, Git and a working NuGet connection for the initial build. This is a source workflow; no claim of a clean-machine installer, Linux/macOS support or a signed Windows binary.

## Native and managed build

PowerShell from the repository root. Stop after any failed command. Build the two SCons targets **sequentially**; they share generated files. These are unoptimized verification builds. ANGLE, AccessKit and D3D12 are off, not prerequisites. Vulkan and OpenGL remain enabled. The build output and binding names intentionally retain upstream ABI identifiers. The editor window, Windows resources and project icon carry Rebot artwork.

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install scons==4.11.1
$env:DOTNET_CLI_HOME = "$PWD\bin\dotnet-home"
$env:NUGET_PACKAGES = "$PWD\bin\nuget-cache"
$env:DOTNET_CLI_TELEMETRY_OPTOUT = '1'
$flags = @('platform=windows','arch=x86_64','module_mono_enabled=yes','optimize=none','debug_symbols=no','d3d12=no','angle=no','accesskit=no','scu_build=yes','scu_limit=8','-j7')
.\.venv\Scripts\scons.exe @flags target=template_release
.\.venv\Scripts\scons.exe @flags target=editor
$editor = (Resolve-Path bin/godot.windows.editor.x86_64.mono.console.exe).Path
& $editor --headless --generate-mono-glue ./modules/mono/glue
.\.venv\Scripts\python.exe modules/mono/build_scripts/build_assemblies.py --godot-output-dir ./bin
.\.venv\Scripts\python.exe tests/python_build/validate_builders.py
dotnet test modules/mono/editor/Godot.NET.Sdk/Godot.SourceGenerators.Tests/Godot.SourceGenerators.Tests.csproj -c Release --no-build --no-restore
.\.venv\Scripts\python.exe modules/mono/tests/rebot/run.py $editor
```

## SDK, versioning and compatibility

The internal source is `bin/GodotSharp/Tools/nupkgs`. The four branded packages are `Rebot.SDK`, `Rebot.Engine`, `Rebot.Editor` and `Rebot.Generators`, pinned together to **1.0.0-dev.8**. No new package is published. Source of truth: `generate_sdk_package_versions` in `modules/mono/build_scripts/build_assemblies.py`. Use SemVer: bump major for incompatible contracts, minor for compatible features, patch for fixes. Bump the prerelease number for each distributed development build; never replace an immutable feed artifact. Promotion to RC or stable requires separate checks. Godot core compatibility still uses 4.9 dev; do not confuse the SDK version with the ABI or a shipped release.

The SDK includes the runtime bindings and private Roslyn generators; editor bindings are Debug-only. Native host lookup still uses the GodotSharp assemblies. The prior `RebotEngine` namespace, Node model, partial classes and ordinary GDScript projects remain supported. Existing Godot SDK projects are not silently switched to Rebot. Development projects built against the old fork SDK need its original feed or an explicit SDK change after backing up. See [managed usage](REBOT_CSHARP.md).

For new projects create a C# solution from the editor's Tools menu. Supply a **project-local** NuGet configuration based on `examples/relay/NuGet.Config`, changing the preview value to the absolute feed directory if the relative path is different. Keep existing package sources intact. Before opening the project, restore from a fresh package cache if an older build shares the same development version. These are development limitations, not a one-click installation.

## Open and play Relay

The sample uses the feed relative to this checkout. In the same PowerShell session:

```powershell
$env:NUGET_PACKAGES = "$PWD\bin\m8-relay-cache"
Push-Location examples/relay
dotnet build Relay.csproj
& $editor --headless --import
& $editor --editor res://Relay.tscn
Pop-Location
```

Run the scene with F6. Enter replays the sequence. Escape changes to Signal Run, where left/right arrows move and Space jumps. Escape returns to the movie. Select **Motion** for the original clip editor. Select **Sequence** for Timeline bindings. Open the **Rebot Timeline** bottom dock for preview and cue editing. Drag the ruler to sample a frame without firing events. Drag a cue lane to move a cut, audio start or event. Standard editor undo/redo applies to cue moves. The dock binds a direct child called `Sequence` with the sample script. It is an experimental project plugin, not an engine-wide workspace or replacement for AnimationTree. Preview samples live node values: stop, return to the desired pose and review scene changes before saving.

## Export and QA

The Windows Desktop preset points to the matching compiled release template relative to the sample. The SDK restores the .NET Windows runtime pack. Keep the executable, PCK, console wrapper and managed data directory together. The test uses a temporary project under `bin`, checks return codes and success markers, and refuses an existing output folder. The editor test changes a value in the copy only.

```powershell
.\.venv\Scripts\python.exe modules/mono/tests/rebot/verify_relay.py $editor --export-to bin/RelayNewRun
```

Manual export, using a fresh directory and the same environment:

```powershell
$game = (New-Item -ItemType Directory -Path bin/ManualRelay -ErrorAction Stop).FullName
Push-Location examples/relay
& $editor --headless --export-release 'Windows Desktop' "$game\Relay.exe"
Pop-Location
Push-Location $game
.\Relay.console.exe --headless --fixed-fps 24 --quit-after 12 -- --verify
.\Relay.console.exe --headless --fixed-fps 60 --quit-after 100 -- --verify-2d
Pop-Location
```

Expected markers: `REBOT_RELAY_OK`, `REBOT_2D_OK`. The managed check compares two passes of 96 frame samples and checks camera, audio startup, signal count and silent seeking. It does not assert sample-perfect audio or cross-device bitwise image equivalence. A standalone application test is not equivalent to a fresh OS installation test.

Optional GPU capture using a real window and a Vulkan-capable driver:

```powershell
$movie = (New-Item -ItemType Directory -Path bin/RelayMovie -ErrorAction Stop).FullName
& $editor --path examples/relay --rendering-method forward_plus --rendering-driver vulkan --audio-driver Dummy --write-movie "$movie\Relay.png" --fixed-fps 24 --quit-after 96 --disable-vsync
```

If the SDK cannot be found, check package mapping, directory depth and cache. If the editor loads a placeholder, build the C# project first, verify name and net10.0, then reopen. A missing export template must be fixed by compiling the matching managed target, not by substituting a stock player. Report unsupported drivers separately; do not enable RT implicitly.

## Private QA archives

Only after testing a fresh export, run this from the root. Use the actual version of the runtime pack in the exported dependencies. The package tool refuses an existing destination; it does not sign, tag, push or publish. The local editor ZIP has the same binary/feed/sample layout as the checkout but does not include toolchains. Keep all files together. Actual redistribution remains blocked pending review of optional and transitive dependencies.

```powershell
.\.venv\Scripts\python.exe misc/scripts/package_rebot_preview.py bin/RelayNewRun bin/m8-relay-cache/microsoft.netcore.app.runtime.win-x64/10.0.16 bin/PrivatePreview
Get-FileHash bin/PrivatePreview/*.zip -Algorithm SHA256
```

Extract each archive into a fresh directory. Run the console player with `--headless --fixed-fps 24 --quit-after 12 -- --verify` from the game directory. A successful local run is not an independent Windows installation test. The preview packages use sorted members and fixed archive timestamps but the underlying binaries and NuGet files may vary across builds.

## Production tools regression

Use the incremental or clean managed build above. Run from repository root with an unused output directory. The verifier creates a disposable project and runs editor, player, 3D sensor, loopback ENet and editor-dock assertions. It does not modify sample source scenes. Allow loopback UDP. Keep the entire export directory together.

```powershell
$editor = (Resolve-Path bin/godot.windows.editor.x86_64.mono.console.exe).Path
.\.venv\Scripts\python.exe modules/mono/tests/rebot/verify_relay.py $editor --export-to bin/RelayFreshCheck
if ($LASTEXITCODE -ne 0) { throw 'Relay verification failed' }
.\bin\RelayFreshCheck\Relay.console.exe --rendering-method forward_plus --rendering-driver vulkan --resolution 1280x720 --audio-driver Dummy -- --profile-relay
```

For inline GPU query testing use an imported, managed-built Relay project and the whole test script path. The test reads actual mesh geometry. A skip on unsupported hardware **is not a pass**. Look for `REBOT_VISIBILITY_OK` and investigate any shader diagnostics. No Python or trainer is needed by the player.

```powershell
$test = (Resolve-Path modules/mono/tests/rebot/check_visibility.gd).Path
dotnet build examples/relay/Relay.csproj
& $editor --headless --path examples/relay --import
& $editor --path examples/relay --rendering-method forward_plus --rendering-driver vulkan --audio-driver Dummy --quit-after 120 --script $test
```

## Windows PhysX private QA build (opt-in)

Use the flags and managed build steps above with the following changes. From a fresh checkout, before invoking SCons, run `powershell -NoProfile -File misc/scripts/build_physx.ps1` with CMake 4.5.1 and VS 18 2026 x64. The helper checks out a pinned revision under bin, disables the sample FreeGLUT copy and builds static CPU libraries. It refuses an existing checkout. Set `$env:REBOT_PHYSX='1'` for **both** SCons commands. For normal builds omit this variable. Do not distribute these experimental results.

```powershell
$editor = (Resolve-Path bin/godot.windows.editor.x86_64.mono.console.exe).Path
$py = '.\.venv\Scripts\python.exe'
& $py tests/physics/physx/verify.py $editor
if ($LASTEXITCODE) { throw 'Physics checks failed' }
& $py modules/mono/tests/rebot/verify_relay.py $editor --physx --vulkan --export-to bin/NewCpuPlayer
if ($LASTEXITCODE) { throw 'Export validation failed' }
& $py misc/scripts/package_rebot_preview.py bin/NewCpuPlayer bin/m8-relay-cache/microsoft.netcore.app.runtime.win-x64/10.0.16 bin/NewPrivateQA
if ($LASTEXITCODE) { throw 'Packaging failed' }
& $py misc/scripts/rebot_release_check.py --archives bin/NewPrivateQA --write-sbom bin/NewPrivateQA.cdx.json
if ($LASTEXITCODE) { throw 'Inventory failed' }
& $py misc/scripts/rebot_release_check.py --archives bin/NewPrivateQA --release
```

The last gate is expected to **fail** until review. Supply the matching runtime pack, not an arbitrary version. The Relay preview lock snapshot in misc/scripts is tied to these package bytes. Verify an extracted project with `dotnet restore --locked-mode --lock-file-path <absolute-lock-path>` and a fresh local package cache. Rebuilding packages can change hashes. Do not refresh locks automatically.
