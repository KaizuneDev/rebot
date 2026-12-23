// meta-name: Rebot | Player Controller
// meta-description: Move a parent Node2D with directional actions. Requires Rebot.SDK with behaviours enabled.
// meta-space-indent: 4

using _BINDINGS_NAMESPACE_;
using RebotEngine;

public partial class _CLASS_ : RebotBehaviour
{
    [RebotRange(0, 1000)] public float Speed { get; set; } = 240;

    public override void Update(float deltaTime)
    {
        if (GetParent() is Node2D player)
            player.Position += Input.GetVector("ui_left", "ui_right", "ui_up", "ui_down") * Speed * deltaTime;
    }
}
