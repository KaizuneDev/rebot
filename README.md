<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="misc/logo/logo.svg">
    <img src="misc/logo/logo_outlined.svg" width="390" alt="Rebot Engine">
  </picture>
</p>

# Rebot Engine · development preview

An open-source [Godot](https://github.com/godotengine/godot) fork exploring C# gameplay and cinematic production in the same editor. This is development source, **not a released 1.0 product**. Start with the [Windows build and export guide](REBOT_BUILD_INSTRUCTIONS.md). No public binary or NuGet installation is promised.

![Relay: four seconds of engine-rendered animation with a camera cut](misc/logo/rebot-relay.webp)

*Relay* is a 24 fps, 96-frame scene captured through Vulkan Forward+ in this checkout. The preview is silent. The [project](examples/relay/project.godot) includes the original audio cue, two cameras, editable animation curves, an experimental timeline dock and a managed event handler. Press Enter to replay, Escape to switch to the native 2D game, and Space to jump.

## What is here

- C# preference for new managed projects, with GDScript retained. [RebotBehaviour and Inspector attributes](REBOT_CSHARP.md) compile into opt-in games.
- Private [Rebot SDK packages](modules/mono/REBOT_SDK.md), ten script templates and a project-scoped feed example. The runtime retains upstream binding and project-format compatibility identifiers.
- A sample timeline plugin for one animated clip, a camera cut, one audio cue and an event. It uses AnimationPlayer; it is **not** a general NLE, an Animator replacement or a full film studio.
- Existing scene, rendering, animation, native 2D and physics systems remain available. A new PhysX default, dedicated VFX graph, ML toolkit, new video decoders and turnkey native WebRTC are not included.

## Development and evidence

[Milestone report](REBOT_MILESTONE_8.md) · [Feature status](REBOT_FEATURE_STATUS.md) · [Release gates](REBOT_RELEASE_CHECKLIST.md) · [Architecture](REBOT_ARCHITECTURE.md) · [Roadmap](REBOT_RELEASE_ROADMAP.md) · [Changes](REBOT_CHANGELOG.md)

For inherited APIs consult the [upstream documentation](https://docs.godotengine.org/en/latest/). Report Rebot-specific problems to the [fork](https://github.com/KaizuneDev/rebot/issues), including commit, platform, driver and minimal reproduction. Check [contribution guidance](CONTRIBUTING.md) for inherited coding conventions.

## License and credits

MIT. Rebot builds on the work of the Godot Engine contributors, Juan Linietsky and Ariel Manzur. Keep the [license](LICENSE.txt), [authors](AUTHORS.md), [donors](DONORS.md), [third-party declarations](COPYRIGHT.txt) and [dependency notes](THIRD_PARTY_LICENSES.md). Rebot is an independent fork, not an official Godot build.
