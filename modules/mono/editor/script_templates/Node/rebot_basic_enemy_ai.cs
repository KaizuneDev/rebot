// meta-name: Rebot | Basic Enemy AI
// meta-description: Follow a 2D target in range without pathfinding. Requires Rebot.SDK with behaviours enabled.
// meta-space-indent: 4

using _BINDINGS_NAMESPACE_;
using RebotEngine;

public partial class _CLASS_ : RebotBehaviour
{
    [RebotField] public Node2D Target { get; set; }
    [RebotRange(0, 2000)] public float Radius { get; set; } = 300;
    [RebotRange(0, 500)] public float Speed { get; set; } = 80;

    public override void FixedUpdate(float fixedDeltaTime)
    {
        if (GetParent() is Node2D enemy && IsInstanceValid(Target) &&
            enemy.GlobalPosition.DistanceSquaredTo(Target.GlobalPosition) <= Radius * Radius)
            enemy.GlobalPosition = enemy.GlobalPosition.MoveToward(Target.GlobalPosition, Speed * fixedDeltaTime);
    }
}
