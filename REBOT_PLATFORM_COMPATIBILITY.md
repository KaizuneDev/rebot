# Target matrix — private QA, no supported stable downloads

| Target | Native editor | Managed SDK | Runtime | Standalone | Status |
|---|---|---|---|---|---|
| Windows x64 | Incremental build and launch | .NET 10, dev.8 packages reused and tested | release template built | Extracted game ran on build host | Supported with limitations for local QA only |
| Linux x64 | Not run | Not run | Not run | Not run | Not supported in this distribution |
| macOS arm64 | Not run | Not run | Not run | Not run | Not supported in this distribution |
| macOS x64 | Not run | Not run | Not run | Not run | Not supported in this distribution |

Only Windows PhysX CPU was built. Other targets need platform-specific SDK compilation and linking. The unexecuted desktop smoke jobs do not test standalone Linux/macOS exports. Validate on an authorized runner and physical graphics/audio hardware. Linux requires C++ tools, .NET, X11/XInput or Wayland, ALSA/Pulse, graphics loader and ICD; verify actual ldd results per distribution. macOS uses the engine's Metal path where available, or an appropriate compatibility backend. Vulkan requires a translation layer such as MoltenVK, not native macOS Vulkan. Validate app bundle architecture, dependencies, input, devices and notarization separately.
