# Physics | preserve two independent servers

The factory in `servers/physics_3d/physics_server_3d_manager.cpp` resolves the configured server, then the registered default, then a dummy fallback. `modules/godot_physics_3d` registers a default. The editor explicitly writes Jolt for new projects in `EditorNode::get_initial_settings`. These are different policies. `modules/godot_physics_2d` registers its own server; 2D remains native and independent.

Proposed PhysX 5 integration: separate optional module behind PhysicsServer3D, with explicit SDK build checks and a CPU path first. Map space, shape, body and joint RIDs to owned records. Apply queued edits before simulation, fetch results, then dispatch buffered contacts outside the simulation lock. Preserve layer/mask semantics, world units, sleeping, material combination and object ID validity. Expose counters for steps, pair count, queries, active bodies and synchronization cost.

Gate a new-project default on pinned-source licensing, platform builds, CPU-only CI, ray/shape casts, triggers, CCD, joints, vehicles, character slope tests and documented differences versus Jolt. Never silently reinterpret existing physics settings. GPU support, deformables and articulation features each require separate capability and distribution review. No PhysX integration or default change in this baseline.
