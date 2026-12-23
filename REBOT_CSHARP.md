# Rebot | C# and compatibility

## Baseline and design

`modules/gdscript/` includes the tokenizer, parser, analyzer, compiler and VM. Keep GDScript registered. `core/object/script_language.cpp` provides ScriptServer; no parser or bytecode changes are needed for a language preference. The original Create Script dialog picks GDScript unless editor project metadata remembers another choice. New projects get initial settings via EditorNode and ProjectOperations. Prefer a registered C# language only for marked projects; a remembered valid choice wins.

`modules/mono/` is an existing .NET integration, disabled by default in SCons. `csharp_script.cpp` implements the language and script instances; `mono_gd/gd_mono.cpp` hosts .NET via hostfxr on desktop. `glue/GodotSharp` contains generated bindings, managed callbacks and ScriptManagerBridge. `editor/GodotTools` owns solution/project generation, IDE messaging, build diagnostics and the managed export plugin. `editor/Godot.NET.Sdk` delivers MSBuild integration and Roslyn generators. Preserve these boundaries and the separate preview bindings switch.

Use a partial Node-derived component in the game assembly, not a second host or an alternative scene graph. Retain native process priority, pause and deletion. Keep generated bindings untouched. No global managed list retaining scenes across unload. Explicitly test order, disabled startup, deferred work cancellation, temporary detach, destruction and import of a project without the new option. Later: map Inspector attributes to the same generated property metadata as Export, with diagnostics for unsupported types and conflicts. Keep existing exported field names stable. Validate rebuild, debugger, game export and reload separately.

Migration must start read-only: inventory attached scripts by path/UID and language, report dynamic calls, signals, unsupported types and resources, allow incremental replacement by scene, and compare behavior before switching references. Never delete a GDScript source automatically.
