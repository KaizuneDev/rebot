# PhysX 5.7 CPU | partial acceptance, full parity FAIL

Windows x64 editor `cab7ac004c610a922ca806a65de451d3ba39d64c`. Run `python tests/physics/physx/verify.py <editor.console.exe>`. Local log bin/final-stage-x77mr5_y/review-physics.log ended with REBOT_PHYSX_OK backends=3 scenes=15. This is real native actor/constraint/contact evidence, not a name check. The default engine provider is unchanged.

* A new serialized two-body D6 scene disabled connected collisions, drove both axes and reversed direction. Initial test caught inverted twist (-0.688887 rad); corrected conversion produced X=0.455555 and twist=0.688887 at tick 70, then 0.250406 and 0.370936 at tick 102. Switching to angular spring brought twist to 0.00000363 at tick 195. Three PxD6Joint constructions, zero unwanted contacts. Linear velocity servo uses a finite gain of 100 with the configured drive limit. This is not equivalence for every motor tuning or frame convention.
* Existing round-trip tests covered fixed, pin/spherical, hinge/revolute, prismatic, cone and D6 construction. Linear spring returned near its anchor. Mask, exception restoration, disabled compound child and trigger isolation passed on three backends. Body exception RIDs are not persistent asset IDs. Regenerate runtime lists on load.
* Verified saved custom center and principal moments and changed them at runtime. No unrestricted off-diagonal tensor editing or exhaustive invalid-input testing. Unsupported plane triggered diagnosed whole-space fallback; replacing it restored native contacts.
* Speculative CCD, 32 bodies in four volleys, spin, compounds, 180 m/s, 0.05 thick plate. At 30/60/120 Hz respectively: 128 contacts by shot, zero tunnels, zero nonfinite samples per rate; scene wall times 524726/298483/295946 microseconds. Single observations, not a guarantee.
* Excluded: distance constraints, break thresholds/events, full general-tensor and joint tuning parity, explicit per-child masks, arbitrary trigger exceptions, angular drive sweeps, broadphase and specialized debug overlays. Existing contact points and trace data are not a complete debugger. No CUDA, Linux or macOS PhysX claim.

## Follow-up — native PhysXLink3D, Windows x64

Tested the working tree committed as `afa47cc6286c12009f713807c2a66a029a20b29c`. Run `python tests/physics/physx/verify.py <editor.console.exe>` with the pinned SDK build. `REBOT_PHYSX_OK backends=3 scenes=16` (exit 0). Evidence in local `physx-advanced-qdcbomfe/physics2.log` under bin. Results below supersede the corresponding historical exclusions only.

| Check | Status | Evidence |
|---|---|---|
| Distance limits, local offset, reload | PASS | link_roundtrip saves a TSCN, bypasses the cache on reload, verifies Y near -1.75 then -1.25 after live shortening. |
| Force failure, topology change, repair and fixed torque failure | PASS | At ticks 190/255/290: Y -3.883/-1.000/-2.590, event totals 1/1/2. Native PxDistanceJoint and PxFixedJoint required. Broken state is runtime only. |
| Native 2D coexistence | PASS | Simultaneous RigidBody2D reached Y 9781.27; Relay also reported floor, ray and jump. Shared clock, separate solvers. |
| D6 drive reversal and spring | PASS | First (0.455555, 0.688887), second (0.250406, 0.370936), spring 0.00000363. |
| CCD volatility sample | PASS | 128/128 contacted per rate, no invalid or tunneled shots. 30/60/120 Hz wall µs 395678/394668/366859, peak bytes 47133658/47142962/47125998. Trace enabled, developer workload, not isolated timings. |
| Debug samples and dock registration | PASS | Harness requires active actor and joint anchor sample. Relay printed REBOT_PHYSICS_DOCK_OK. |
| Live transport, picking and overlay accuracy | NOT TESTED | No interactive end-to-end acceptance. |
| Complete joint and debugging parity | FAIL | No gear/rack, break controls on arbitrary existing joints, complete limit visualization, cast traces or simulation controls. Distance spring tuning and endpoint replacement need additional tests. |
| GPU-requested CPU route | PASS | REBOT_PHYSX_GPU=1 reported CUDA dynamics not linked; 290-tick link fixture still returned 0. No GPU runtime initialization. |
| GPU simulation | BLOCKED | CPU-only build. No CUDA or GPU package clearance. |

## GameObject build regression

PASS for the unchanged 16-fixture Windows suite: REBOT_PHYSX_OK backends=3 scenes=16. CCD at 30/60/120 Hz: respectively 338519, 415857 and 274153 microseconds of fixture wall time, 128/128 shots contacting per rate, zero nonfinite and tunnel counts. Not evidence for unimplemented constraints or GPU dynamics. No physics backend change in this checkpoint.

## Gear and rack-and-pinion couplings — Windows x64, `e8fb472e3f10297703770d73baecc1e6db35e2a7`

Built with `REBOT_PHYSX=1`, PhysX 5.7.0 (`176bc52d9605cedf79a5631ca42a42716f5f6d9d`), MSVC 14.5, editor target in 3 min 08 s incremental. `python tests/physics/physx/verify.py bin/godot.windows.editor.x86_64.mono.console.exe` printed `REBOT_PHYSX_OK backends=3 scenes=17` (exit 0, log `bin/object-qa-_qmf1dj2/gear-physics.log`, gitignored).

New fixture `tests/physics/physx/gear_link.gd`, run on the PhysX server only, trace output:

```
REBOT_JOINT type=PxRevoluteJoint        (hinge A, native motor 4 rad/s)
REBOT_JOINT type=PxRevoluteJoint        (hinge B)
REBOT_LINK type=PxGearJoint
REBOT_GEAR omega_a=-3.99999976158142 omega_b=7.99993515014648 ratio=2.0
REBOT_JOINT type=PxRevoluteJoint        (pinion, native motor 2*pi rad/s)
REBOT_JOINT type=PxPrismaticJoint       (rack slider, limits +/-5)
REBOT_LINK type=PxRackAndPinionJoint
REBOT_RACK omega=-6.28318452835083 rack=(-0.999993, 0.0, 0.0) ratio=6.28318530717959
REBOT_COUPLING_OK
```

| Item | Result | Evidence |
|---|---|---|
| D01 gear constraint | PASS (CPU) | SDK row `ratio * omega_a + omega_b = 0` holds to 0.1 % after 90 ticks at 60 Hz with hinge drift correction (`setHinges`) active; scene saved and reloaded before simulation |
| D02 rack and pinion | PASS (CPU) | Rack speed 0.999993 u/s for pinion 2*pi rad/s and ratio 2*pi (`setData` formula `2*pi*rack_teeth/(rack_length*pinion_teeth)` with 20 teeth, 2 units, 10 teeth); drift correction from the native revolute and prismatic joints |
| Backward compatibility | PASS | A hand-written `[node type="PhysXLink3D"] fixed = true` file loads as `MODE_FIXED`, `fixed` reads true, `break_torque` kept; saving writes `mode = 1` and no `fixed =` line; `link_roundtrip.gd` (sets `cable.fixed = true`) unchanged and passing |
| Misconfiguration | PASS (by design) | A coupled joint that is not a HingeJoint3D/SliderJoint3D of the linked body, collapses to a fixed joint, or a zero ratio leaves the link inactive with one warning; verify.py fails any fixture that prints a warning |
| Breakability of couplings | NOT TESTED | `break_force`/`break_torque` are applied to gear and rack joints through `PxJoint::setBreakForce` but no fixture breaks one |
| Articulation-joint couplings | NOT APPLICABLE | The SDK accepts `PxArticulationJointReducedCoordinate` hinges; REBOT has no articulations (D04 unchanged) |
| C# surface | PASS (generated) | `PhysXLink3D.Mode` (`ModeEnum`), `JointA`, `JointB`, `Ratio`, `Fixed` present in regenerated `GodotSharp`; managed lifecycle suite `run.py` exit 0 with the regenerated assemblies |

Unchanged: D03 (general breakability across inherited joints), D04 articulations, D05 GPU, D06 PVD/OmniPVD, D08 stepping controls, D12 independent 2D clock remain FAIL/BLOCKED exactly as listed in `REBOT_ENGINE_1_0_COMPLETE_ENGINEERING_REPORT.md`.

## Simulation stepping controls — D08

`PhysXSimulation` (static, `modules/godot_physics_3d/physx/physx_simulation.h`) holds, single-steps, slows and releases the PhysX solver: `set_paused`, `is_paused`, `step(count)`, `set_speed` (0 < speed <= 100), `get_speed`, `get_tick`, `get_last_step`, `reset_controls`. `RebotPhysXServer::step` consumes the controls before touching any space, so a held solver leaves poses, velocities, areas and the native fallback untouched while `_physics_process` keeps running at the project rate. The same state is reachable from the editor through the debugger channel (`rebot_physx:control` -> pause/resume/step/speed/reset, registered only when a debugger is attached and unregistered at shutdown), and every streamed frame carries `tick`, `delta`, `paused`, `speed` for timestep inspection. C#: `PhysXSimulation.SetPaused/IsPaused/Step/SetSpeed/GetSpeed/GetTick/GetLastStep/ResetControls` (generated).

| Check | Result | Evidence |
|---|---|---|
| Hold | PASS | `tests/physics/physx/stepping.gd`: 30 ticks held, position, non-zero velocity and tick count unchanged |
| Single step | PASS | `step(1)` advances exactly one tick (tick+1, position lower), then holds again for 29 ticks |
| Speed | PASS | half speed released for 60 ticks at 60 Hz, no damping: dv = -4.8999947 vs -4.9 expected, `last_step` 0.0083333 s |
| Reset | PASS | `reset_controls` restores live simulation and speed 1 |
| Editor controls | PASS (presence) / NOT TESTED (round trip) | Relay dock adds `Pause solver`, `Step 1`, `speed` spin box, disabled until a session streams a frame (`REBOT_PHYSICS_DOCK_OK controls=3`); sending over a live remote-debug session is not exercised by the headless suite |
| Scene-tree pause | NOT APPLICABLE | the controls hold the solver, not the tree; `get_tree().paused` is unchanged |

Suite: `REBOT_PHYSX_OK backends=3 scenes=18`.

## General breakability of inherited joints — D03

`Joint3D` (all six inherited joint nodes: Pin, Hinge, Slider, ConeTwist, Generic6DOF and their PhysX mappings) gains `break_force` and `break_torque` (0 = unbreakable), `is_broken()`, `repair()` and a `broken` signal. The PhysX server reads the limits from the node through a RID registry, passes them to `PxJoint::setBreakForce`, drops a broken joint from the topology until `repair()` and raises the signal on the main loop after the step. Other servers ignore the limits and the node shows a configuration warning when they are set outside PhysX. C#: `Joint3D.BreakForce`, `BreakTorque`, `IsBroken()`, `Repair()`, event `Broken` (generated).

| Check | Result | Evidence (`tests/physics/physx/joint_break.gd`) |
|---|---|---|
| Force break | PASS | PinJoint3D, 10 kg hanging (98 N) with `break_force = 50`: broken at tick 1, ball falls (`y < -1.2`, `vy < -0.5` by tick 30) |
| Torque break | PASS | HingeJoint3D (Z axis) with `break_torque = 0.5`: intact until an off-axis torque impulse of 4 N·m·s at tick 30, broken the same tick |
| Unlimited control | PASS | A second PinJoint3D without limits holds its 10 kg body at y = -1.0 for 120 ticks |
| Repair | PASS | `repair()` + `break_force = 0` rebuilds the native joint; ball held at y = -1.0 at tick 120 |
| Other servers | NOT APPLICABLE | GodotPhysics3D and Jolt keep the joint unbreakable (configuration warning, no behavior change) |

Suite: `REBOT_PHYSX_OK backends=3 scenes=19`.
