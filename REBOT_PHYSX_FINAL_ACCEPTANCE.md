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
