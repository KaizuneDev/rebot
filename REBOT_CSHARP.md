# Rebot | C# and compatibility

## Baseline and design

`modules/gdscript/` includes the tokenizer, parser, analyzer, compiler and VM. Keep GDScript registered. `core/object/script_language.cpp` provides ScriptServer; no parser or bytecode changes are needed for a language preference. The original Create Script dialog picks GDScript unless editor project metadata remembers another choice. New projects get initial settings via EditorNode and ProjectOperations. Prefer a registered C# language only for marked projects; a remembered valid choice wins.

`modules/mono/` is an existing .NET integration, disabled by default in SCons. `csharp_script.cpp` implements the language and script instances; `mono_gd/gd_mono.cpp` hosts .NET via hostfxr on desktop. `glue/GodotSharp` contains generated bindings, managed callbacks and ScriptManagerBridge. `editor/GodotTools` owns solution/project generation, IDE messaging, build diagnostics and the managed export plugin. `editor/Godot.NET.Sdk` delivers MSBuild integration and Roslyn generators. Preserve these boundaries and the separate preview bindings switch.

Use a partial Node-derived component in the game assembly, not a second host or an alternative scene graph. Retain native process priority, pause and deletion. Keep generated bindings untouched. No global managed list retaining scenes across unload. Explicitly test order, disabled startup, deferred work cancellation, temporary detach, destruction and import of a project without the new option. Rebot exports share the property metadata and default-value generation used by Export; see the supported subset below. Keep existing exported field names stable. Validate rebuild, debugger, game export and reload separately.

Migration must start read-only: inventory attached scripts by path/UID and language, report dynamic calls, signals, unsupported types and resources, allow incremental replacement by scene, and compare behavior before switching references. Never delete a GDScript source automatically.

## Using the first slice

Use the **managed editor built from this checkout** with a .NET 10 runtime and a compatible SDK. The Project Manager sets `dotnet/project/prefer_csharp=true` through `EditorNode::get_initial_settings` in managed builds. The initial Create Script selection is a remembered available language, then the project preference if available, then GDScript, then the first registered language. An unmarked project retains the original GDScript default. The preference checks registration, not whether all SDK components are installed. It does not force a C# project, select a particular template, or disable GDScript.

Newly generated C# project files request `<EnableRebotBehaviours>true</EnableRebotBehaviours>`. This is separate from the language preference. On a compatible existing project, opt in explicitly inside a PropertyGroup, or omit the property to keep the base type out of compilation. The legacy migration path does not set it. Only use standard GodotSharp bindings and the bundled source generators. The alternate `EnableGodotDotNetPreview` path is not covered. This is a source-level API compiled into the game assembly; there is not yet a shared Rebot ABI across separate game assemblies.

**Development packages:** the fork currently shares the upstream `4.9.0-dev` NuGet identities. Do not publish or mix these packages with another build. The test runner below uses a fresh package cache, a project-scoped local package source and package mapping. To develop a game manually, resolve the Godot packages from the checkout's `bin/GodotSharp/Tools/nupkgs` folder; the stock upstream SDK does not contain Rebot components. For a fresh test project, use the `NuGet.Config` pattern below next to its project file, substituting the absolute local directory. Do not overwrite an existing configuration. Start the editor and build from a shell with a fresh project-specific `NUGET_PACKAGES` directory if another dev package is cached. The example only permits Microsoft packages from the public source; add any other game dependencies explicitly.

```xml
<configuration>
  <packageSources>
    <clear />
    <add key="local" value="ABSOLUTE_PATH_TO_LOCAL_NUPKGS" />
    <add key="nuget.org" value="https://api.nuget.org/v3/index.json" />
  </packageSources>
  <packageSourceMapping>
    <packageSource key="local"><package pattern="Godot*" /></packageSource>
    <packageSource key="nuget.org"><package pattern="Microsoft.*" /></packageSource>
  </packageSourceMapping>
</configuration>
```

Generate the C# solution from the editor, attach a C# script to a Node, replace the default Node template with a partial class matching the file name, then build and play. Example `Spin.cs` as a child of a Node2D:

```csharp
using Godot;
using RebotEngine;

public partial class Spin : RebotBehaviour
{
    [RebotHeader("Movement")]
    [RebotRange(-10, 10, 0.1)]
    public float RadiansPerSecond { get; set; } = 1;

    [RebotField] private bool _reverse = false;

    public override void Update(float deltaTime)
    {
        if (GetParent() is Node2D pivot)
            pivot.Rotate((_reverse ? -1 : 1) * RadiansPerSecond * deltaTime);
    }
}
```

`RebotField` exports supported fields or readable/writable properties, including private fields. `RebotHeader` begins an Inspector group on an exported member. `RebotRange` implies export; optional step defaults to 1 for integer or 0.01 for floating-point values. It is an editor hint, not runtime clamping. Invalid limits, non-positive steps, unsupported range targets or simultaneous Export and RebotRange are rejected; `REB0101` covers invalid ranges on recognized members. Keep ordinary Godot attributes for unaffected scripts. No custom drawers or component registration attribute yet.

## Lifetime contract

| Event | When it runs |
| --- | --- |
| Awake | Once on first tree entry, even when `Enabled` is false. Set references here; descendants may not yet be ready. |
| OnEnable | After Awake if enabled; again on activation or re-entry. |
| Start | Once immediately before the first eligible fixed or idle tick. Disabling here cancels that tick. |
| FixedUpdate | Per native physics step, zero or more per rendered frame. |
| Update | Per enabled idle pass. |
| LateUpdate | Deferred from that Update with the same delta, in the main-thread post-process message flush. Not an end-of-render hook. Disabling, exiting or queueing deletion cancels pending work. |
| OnDisable | On deactivation, tree exit or destruction of an active instance. Temporary removal is not destruction. |
| OnDestroy | Predelete for an awakened component, after deactivation, including if already detached. No callback is owed for a node never entered. |

Use `ExecutionOrder` to set both native priorities (lower first within one process group); equal priorities use tree order. Startup and exit use native tree traversal, not a scene-wide Awake barrier. `Enabled` controls this component only. Native pause and process modes still apply and do not themselves mean OnDisable. Use `QueueFree()` inside callbacks. Do not manually invoke engine callbacks or change native processing behind the component's back. Main-thread scripts only. Reload, exception recovery, deferred calls from other groups, and teardown during engine shutdown need separate tests.

## Rebuild and verify

From the source root in PowerShell, with x64 MSVC, the Windows SDK, Python and .NET installed:

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install scons==4.11.1
.\.venv\Scripts\scons.exe platform=windows arch=x86_64 target=editor module_mono_enabled=yes optimize=none debug_symbols=no d3d12=no angle=no accesskit=no scu_build=yes scu_limit=8 -j6
$editor = (Resolve-Path bin/godot.windows.editor.x86_64.mono.console.exe).Path
& $editor --headless --generate-mono-glue ./modules/mono/glue
.\.venv\Scripts\python.exe modules/mono/build_scripts/build_assemblies.py --godot-output-dir ./bin
.\.venv\Scripts\python.exe tests/python_build/validate_builders.py
dotnet test modules/mono/editor/Godot.NET.Sdk/Godot.SourceGenerators.Tests/Godot.SourceGenerators.Tests.csproj -c Release --no-build --no-restore
.\.venv\Scripts\python.exe modules/mono/tests/rebot/run.py $editor
```

Check each exit status. The integration runner requires both scripting modules, a writable editor output directory, local packages and access to any missing .NET reference packs. It creates a temporary project under the editor directory, runs an editor plugin, compiles both opt-out and opt-in games and executes a fixed-rate headless scene. It fails on engine errors, missing success markers, unexpected compile results or timeouts. No global NuGet source registration is needed. See [status](REBOT_DEVELOPMENT_STATUS.md) for evidence and limitations.
