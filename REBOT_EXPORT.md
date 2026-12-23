# QA export and verification | Windows x64

Use [the build steps](REBOT_BUILD_INSTRUCTIONS.md). From the repository root, choose **new** destinations. The following invokes the real Windows template, launches the player, tests CPU fallback and Vulkan, then checks the SDK and file set. Do not set REBOT_GRAPH_CAPTURE during the entire suite; the supplied graph is a separate debug capture.

```powershell
$editor = (Resolve-Path bin/godot.windows.editor.x86_64.mono.console.exe).Path
$python = '.\.venv\Scripts\python.exe'
& $python modules/mono/tests/rebot/verify_relay.py $editor --vulkan --graph bin/RebotGraph/graph.json --export-to bin/NewPlayer
if ($LASTEXITCODE) { throw 'Verify and repair the player first' }
& $python misc/scripts/rebot_manifest.py bin/NewPlayer bin/NewPlayer.sbom.json
if ($LASTEXITCODE) { throw 'Missing or mismatched player' }
& $python misc/scripts/rebot_manifest.py bin/NewPlayer bin/NewPlayer.sbom.json --verify
if ($LASTEXITCODE) { throw 'Inventory changed' }
```

Without `--vulkan`, the harness tests CPU/headless operation only. Without `--graph`, it doesn't load the external capture. Keep the whole exported directory together, including the PCK and managed data directory. Verification is against the local NuGet artifacts, source declarations and all player bytes; additional files also invalidate the snapshot. Use Python 3.11+ with this verifier. A mismatch is a stop, not an instruction to regenerate trust. No authentication, distribution, rollback or signature is provided. These are development builds, not release archives. See [licensing gates](REBOT_THIRD_PARTY_LICENSES.md).
