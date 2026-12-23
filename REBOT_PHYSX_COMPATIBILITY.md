# PhysX 5.7 CPU compatibility — experimental

Windows x64 MSVC static build only. No change to default selection, runtime switching, CUDA or 2D. Use the pinned build script and set REBOT_PHYSX=1 for both editor and template. Select `PhysX 5 (Experimental)` in Project Settings before starting the process. Run `python tests/physics/physx/verify.py <console-editor>` from the checkout. The harness requires actual PhysX actor, contact, constraint and mass traces and fails on unexpected warnings or fallback. The packaged editor returned `REBOT_PHYSX_OK backends=3 scenes=14`.

| Feature | Native mapping / evidence | Boundary |
|---|---|---|
| Pin | Spherical joint, anchor retained then released, twice in one process | Not a general distance constraint |
| Hinge | Revolute joint, reflected B frame corrected and local Z mapped to X; limits round-tripped and edited | Motor mapping present; torque and direction parity not certified |
| Slider | Prismatic with locked twist, otherwise D6 | Fixture bounds linear motion; softness tuning not equivalent |
| Cone twist | D6 cone/twist spans | Anchor and construction tested, not exhaustive angular sweeps |
| Fixed | Fully locked Generic6DOF maps to PxFixedJoint | No separate node needed |
| Generic6DOF | D6 free, locked and bounded axes; runtime linear spring | Free X moved then returned to 24.99998 from a nominal 25. No angular springs, D6 motors, calibrated solver tuning, break thresholds or dedicated distance joint support. Do not use those settings. |
| Pair exceptions | Symmetric body RID check, shape-level filter data with body masks, disabled shapes omitted | Both floor-side and probe-side changes tested. Per-child independent masks are not part of this node API. Save joint exclusion properties or reconstruct runtime RID exceptions after loading. No persistent RID guarantees. |
| Areas / queries | Rebot area monitors, layer checks and native query acceleration | 240-tick filter test on PhysX, GodotPhysics3D and Jolt: two entries, two exits; only the selected child lost support. No PhysX trigger claim. |
| Mass properties | Rebot computes the mass frame before solver selection; mass, center, principal axes and moments passed to rigid actors | Saved custom center (0.1,0,0), mass 2 and moments (2,3,4) verified by native getters; changed at runtime to 3 and (4,5,6). Automatic compound center (0.21,0,0) observed. No arbitrary user-entered non-diagonal tensor. Rigid-linear mode uses SDK computation. |
| Debugging | Contact positions go into the existing debug contact buffer. REBOT_PHYSX_TRACE=1 logs native mass, joint types, steps and contacts per topology. Existing editor joint gizmos remain. | No validated new limits/exception, principal-axis, broadphase or sleeping overlay. Debug drawing not visually certified. |
| Unsupported space | Preflight or preparation failure retires the scene, warns and selects the whole-space Godot solver. Rechecks next step. | WorldBoundary plane fell back, supported box restored PhysX, 95 steps and 120 contacts, rest height 0.5. No forced allocation-failure, null SDK, out-of-memory or concurrency test. Unsupported features of both solvers are not emulated. |

Topology changes rebuild the solver scene, so warm starts and costs may differ. The round-trip scene packs six world-connected constraints, reloads from disk bypassing the resource cache, then changes constraints and body parameters. Two-moving-body stress, arbitrary anchor rotation, breakage and parity of inertia under very large mass ratios remain unqualified. No new Inspector options are exposed. The shared legacy Inspector may still show fields not evaluated by this solver.

## Speculative CCD stress, one Windows machine

Four launches per body, 32 bodies per launch, spheres of radius 0.2, alternating two-shape compounds, 180 m/s downward, zero or 20 rad/s spin, plate thickness 0.05, 180 simulation steps at each fixed rate. The harness checks finite transform/velocity, at least one reported contact per launch and centers below -0.2. A launch without contact is a failure. This does not guarantee swept CCD or protection against transient within-step penetration. Spin is about the offset axis; complex tumbling remains open.

| Physics Hz | Contacts by shot | Tunnels | Invalid states | Scene wall µs | Separate process CPU ms | Peak process bytes |
|---|---:|---:|---:|---:|---:|---:|
| 30 | 128/128 | 0 | 0 | 371707 | 1921.875 | 139431936 |
| 60 | 128/128 | 0 | 0 | 401634 | 1750 | 139988992 |
| 120 | 128/128 | 0 | 0 | 639071 | 1328.125 | 139321344 |

Scene wall values come from packaged-physics.log. Separate OS sampling used 15 ms polling of TotalProcessorTime and PeakWorkingSet64 on fresh headless editor processes including startup, not solver-exclusive CPU cost. These are single observations, not a speed comparison or a leak test. No time-based thresholds.
