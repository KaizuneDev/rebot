// meta-name: Rebot | Camera Controller
// meta-description: Follow an assigned 3D target from a fixed world offset. Requires Rebot.SDK with behaviours enabled.
// meta-space-indent: 4

using _BINDINGS_NAMESPACE_;
using RebotEngine;

public partial class _CLASS_ : RebotBehaviour
{
    [RebotField] public Camera3D Camera { get; set; }
    [RebotField] public Node3D Target { get; set; }
    [RebotField] public Vector3 Offset { get; set; } = new(0, 3, 6);

    public override void LateUpdate(float deltaTime)
    {
        if (IsInstanceValid(Camera) && IsInstanceValid(Target) && Offset.Cross(Vector3.Up).LengthSquared() > 0.0001f)
            Camera.LookAtFromPosition(Target.GlobalPosition + Offset, Target.GlobalPosition);
    }
}
