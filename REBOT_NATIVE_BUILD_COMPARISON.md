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
