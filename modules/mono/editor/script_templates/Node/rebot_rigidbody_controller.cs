// meta-name: Rebot | Rigidbody Controller
// meta-description: Apply directional force to a parent RigidBody3D. Requires Rebot.SDK with behaviours enabled.
// meta-space-indent: 4

using _BINDINGS_NAMESPACE_;
using RebotEngine;

public partial class _CLASS_ : RebotBehaviour
{
    [RebotRange(0, 200)] public float Force { get; set; } = 18;

    public override void FixedUpdate(float fixedDeltaTime)
    {
        if (GetParent() is RigidBody3D body)
        {
            var input = Input.GetVector("ui_left", "ui_right", "ui_up", "ui_down");
            body.ApplyCentralForce(new Vector3(input.X, 0, input.Y) * Force);
        }
    }
}
