# Rebot release roadmap

Track evidence in [milestone 8](REBOT_MILESTONE_8.md) and [feature status](REBOT_FEATURE_STATUS.md).

1. Stabilize: reproduce managed editor build, audit registrations, existing changes, dependencies and negative cases.
2. SDK: isolate package identities and versions, preserve managed ABI and old projects, test generation and lifecycle from a fresh cache, compile templates.
3. Editor: establish original marks, splash, About and real authoring workflows. Exercise Inspector write, undo, redo and persistence. Validate restored workspaces at multiple scales.
4. Studio: validate serialized animation and a frame-based two-camera sequence, cues and seeks. Extend to a dedicated authoring surface and independent Animator debugger.
5. Systems: separate test scenes for native 2D/3D, Vulkan capability fallback, physics, VFX, AI, P2P and streaming media. Do not change physics or decoding defaults without parity tests and license evidence.
6. Windows first: compile a matching managed template, publish a test project, start the exported player away from the editor, compare playback and verify resources. Repeat on a clean machine. Linux/macOS need independent runners.
7. Candidate only after implementation and regression gates: two clean builds, reproducibility and dependency review, QA notes, artifact manifest, signing and download/install rehearsal. Never overwrite existing tags.
8. Public release only after candidate feedback, gate approval and authorized publication. Verify remote download hashes and reinstall. No package should claim an API outside the tested surface.
