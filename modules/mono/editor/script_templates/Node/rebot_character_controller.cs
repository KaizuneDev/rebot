// meta-name: Rebot | Character Controller
// meta-description: Move a parent CharacterBody3D in the XZ plane with gravity. Requires Rebot.SDK with behaviours enabled.
// meta-space-indent: 4

using _BINDINGS_NAMESPACE_;
using RebotEngine;

public partial class _CLASS_ : RebotBehaviour
{
    [RebotRange(0, 50)] public float Speed { get; set; } = 5;

    public override void FixedUpdate(float fixedDeltaTime)
    {
        if (GetParent() is not CharacterBody3D body)
            return;
        var input = Input.GetVector("ui_left", "ui_right", "ui_up", "ui_down");
        float vertical = body.IsOnFloor() ? 0 : body.Velocity.Y - 9.8f * fixedDeltaTime;
        body.Velocity = new Vector3(input.X * Speed, vertical, input.Y * Speed);
        body.MoveAndSlide();
    }
}
