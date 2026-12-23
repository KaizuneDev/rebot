// meta-name: Rebot | Animation Controller
// meta-description: Play an existing animation on startup. Requires Rebot.SDK with behaviours enabled.
// meta-space-indent: 4

using _BINDINGS_NAMESPACE_;
using RebotEngine;

public partial class _CLASS_ : RebotBehaviour
{
    [RebotField] public AnimationPlayer Player { get; set; }
    [RebotField] public string Clip { get; set; } = "idle";

    public override void Start()
    {
        if (IsInstanceValid(Player) && Player.HasAnimation(Clip))
            Player.Play(Clip);
    }
}
