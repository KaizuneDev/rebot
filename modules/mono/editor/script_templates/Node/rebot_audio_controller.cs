// meta-name: Rebot | Audio Controller
// meta-description: Play an assigned audio source on the accept action. Requires Rebot.SDK with behaviours enabled.
// meta-space-indent: 4

using _BINDINGS_NAMESPACE_;
using RebotEngine;

public partial class _CLASS_ : RebotBehaviour
{
    [RebotField] public AudioStreamPlayer Source { get; set; }

    public override void Update(float deltaTime)
    {
        if (Input.IsActionJustPressed("ui_accept") && IsInstanceValid(Source) && Source.Stream != null)
            Source.Play();
    }
}
