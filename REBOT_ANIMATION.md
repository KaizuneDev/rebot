# Animation | three consumers, one source of motion

1. **Clip editor** authors `scene/resources/animation.cpp` and AnimationLibrary. Extend `editor/animation/animation_track_editor.cpp` and the Bezier editor. Do not fork the key format. Add grouped undo, exposure editing and capture around validated property paths. A round trip must preserve tangents, track interpolation, markers and event order.
2. **Animator** owns typed parameters, transition rules, layers and masks. Reuse AnimationTree, AnimationNodeStateMachine, blend trees and 1D/2D spaces under `scene/animation/`. Compile validated transitions to a runtime graph; consume triggers only on a committed transition. A read-only debugger should sample state, progress and weights, not drive evaluation. Define interruption and root-motion ownership before enabling nested layers.
3. **Timeline** owns sequence time and bindings, not clip data. Bind AnimationPlayer or Animator to a track, resolve conflicting writers explicitly and sample AnimationMixer once per evaluation. See [Studio](REBOT_STUDIO.md) for seeks, cuts and capture.

Procedural pose order to validate: source pose, retarget, layer blending, constraints/IK, final output. `scene/3d/` already contains SkeletonModifier3D, two-bone, CCD, FABR, Jacobian and spline IK, look-at and spring bone code. Test a foot target on moving terrain, unreachable targets and zero-length links before a full-body solver. Native 2D uses Skeleton2D and SpriteFrames; extend with a drawing/exposure resource and independent onion-skin preview without changing exported frames.

## Authoring checks

[Timeline image queue](REBOT_CINEMATICS.md) samples an actual AnimationPlayer independently of the runtime Animator state machine. The regression checks clip transforms twice and camera selection against explicit camera images. It does not test motion matching, nested sequences or IK.
