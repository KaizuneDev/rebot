# Rebot managed preview

Use `<Project Sdk="Rebot.SDK/1.0.0-dev.8">` with `TargetFramework` set to `net10.0`, `EnableDynamicLoading` and `EnableRebotBehaviours` set to `true`. The project SDK supplies Rebot.Engine (runtime), Rebot.Generators (build-time only) and, for Debug only, Rebot.Editor. Rebot.Editor also depends on Rebot.Engine. Do not add the generator or editor to player dependencies.

Use `using RebotEngine;` for RebotBehaviour and `using Godot;` for the native API. Inherit from RebotBehaviour in a partial class, override `Update(float deltaTime)` or `FixedUpdate(float fixedDeltaTime)`, and use `GD.Print` for logging. Native assembly identities are retained for host and project compatibility. This is a private development build, not a stable NuGet release. Sources, distribution conditions and local setup: https://github.com/KaizuneDev/rebot .
