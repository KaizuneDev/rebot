# Compatibility matrix | development branch

| Target | Native | Managed | Export and player | Constraints |
|---|---|---|---|---|
| Windows x64 | Functional with limitations: incremental managed editor + template | Development SDK, .NET 10 target | Local Relay player launched independently | Same host as build. No clean install, signing or support promise. |
| Linux | Not validated here | Not validated | Not validated | Native build and desktop QA required. |
| macOS | Not validated here | Not validated | Not validated | Native build, packaging, signing and device QA required. |
| Android / iOS | Not validated | Not validated | Not validated | Target SDK, hardware and managed runtime gates. |
| Web | Not validated | Blocked pending runtime path | Not validated | Do not infer managed Web from native templates. |
| Consoles | Blocked | Blocked | Blocked | Licensed SDKs and authorization required. |

The measured machine used a GeForce RTX 4060 Laptop GPU, NVIDIA 610.78 (Vulkan 1.4.341); Compatibility OpenGL 3.3 and headless checks are separate. No portable minimum RAM, GPU budget or driver floor was established. GPU visibility needs Forward+ compute and indirect buffers, not RT. Use `--cpu-lab` after the game argument separator to force the CPU path. Optional shader queries require explicit RD query support. Do not conflate the in-process ENet test with native WebRTC connectivity.
