// meta-name: Rebot | Empty Behavior
// meta-description: Log when this component first starts. Requires Rebot.SDK with behaviors enabled.
// meta-space-indent: 4

using _BINDINGS_NAMESPACE_;
using RebotEngine;

public partial class _CLASS_ : RebotBehaviour
{
    public override void Start()
    {
        GD.Print($"Started {Name}");
    }
}
