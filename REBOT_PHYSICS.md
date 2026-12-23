# Physics | preserve two independent servers

The factory in `servers/physics_3d/physics_server_3d_manager.cpp` resolves the configured server, then the registered default, then a dummy fallback. `modules/godot_physics_3d` registers a default. The editor explicitly writes Jolt for new projects in `EditorNode::get_initial_settings`. These are different policies. `modules/godot_physics_2d` registers its own server; 2D remains native and independent.

Proposed PhysX 5 integration: separate optional module behind PhysicsServer3D, with explicit SDK build checks and a CPU path first. Map space, shape, body and joint RIDs to owned records. Apply queued edits before simulation, fetch results, then dispatch buffered contacts outside the simulation lock. Preserve layer/mask semantics, world units, sleeping, material combination and object ID validity. Expose counters for steps, pair count, queries, active bodies and synchronization cost.

Gate a new-project default on pinned-source licensing, platform builds, CPU-only CI, ray/shape casts, triggers, CCD, joints, vehicles, character slope tests and documented differences versus Jolt. Never silently reinterpret existing physics settings. GPU support, deformables and articulation features each require separate capability and distribution review. No PhysX integration or default change in this baseline.

## Comparison fixture | functional with limitations

Run `python modules/mono/tests/rebot/physics_parity.py <editor>` with the managed console editor. Each server gets an isolated project/process. Over 180 ticks both Jolt Physics and GodotPhysics3D reported movement, server synchronization, one contact, one area entry and exit, a floor, sleep, masking and a ray hit. Resting Y was 0.380 m vs 0.390 m; motion fractions 0.41650 vs 0.41406. These are not identical solvers. Neither is PhysX. That baseline predated the opt-in provider below. Add lifetime, CCD, joint, vehicle, serialization, race and long-running parity tests before changing defaults. Native 2D floor/ray/jump checks remain separate.

## Opt-in CPU integration (supersedes the entry audit)

`PhysX 5 (Experimental)` is registered alongside existing providers when built with REBOT_PHYSX=1. The server subclasses the existing RID and query implementation. On the serialized physics step it locks each space, updates forces, collision pairs and area monitors, then calls PxScene simulate/fetchResults and publishes dynamic poses and contact data back to server callbacks. It does not run both body solvers on a supported space. Shapes and supported constraints are recreated when topology changes; see [compatibility and measurements](REBOT_PHYSX_COMPATIBILITY.md). The normal solver is retained for unsupported spaces. CPU-only with one worker; no CUDA claim. The existing direct space access handles rays, overlap, shape motion and character motion. Not full parity. See REBOT_KNOWN_ISSUES.md and tests/physics/physx/verify.py.
