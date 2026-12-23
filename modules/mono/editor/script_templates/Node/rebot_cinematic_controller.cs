// meta-name: Rebot | Cinematic Controller
// meta-description: Switch between two assigned cameras after a timed hold. Requires Rebot.SDK with behaviours enabled.
// meta-space-indent: 4

using _BINDINGS_NAMESPACE_;
using RebotEngine;

public partial class _CLASS_ : RebotBehaviour
{
    [RebotField] public Camera3D Wide { get; set; }
    [RebotField] public Camera3D Detail { get; set; }
    [RebotRange(0, 60)] public float HoldSeconds { get; set; } = 3;
    private double _elapsed;

    public override void Start()
    {
        if (IsInstanceValid(Wide))
            Wide.MakeCurrent();
    }

    public override void Update(float deltaTime)
    {
        _elapsed += deltaTime;
        if (_elapsed >= HoldSeconds && IsInstanceValid(Detail))
        {
            Detail.MakeCurrent();
            Enabled = false;
        }
    }
}
