using Godot;

/// One tracked Node3D, local -Z forward. Evaluate from a physics tick.
public partial class Perception3D : Node3D
{
    [Signal] public delegate void AcquiredEventHandler(Node3D target);
    [Signal] public delegate void ForgottenEventHandler();
    [Signal] public delegate void HeardEventHandler(Vector3 origin);

    [Export] public Node3D? Target { get; set; }
    [Export(PropertyHint.Range, "0,200,0.1")] public float Range { get; set; } = 12;
    [Export(PropertyHint.Range, "1,360,1")] public float FieldOfView { get; set; } = 90;
    [Export(PropertyHint.Range, "0,30,0.05")] public float MemorySeconds { get; set; } = 2;
    [Export(PropertyHint.Layers3DPhysics)] public uint Occluders { get; set; } = 1;
    [Export] public float HearingRadius { get; set; } = 10;
    public Vector3 LastKnown { get; private set; }
    public bool InSight { get; private set; }
    public bool Tracking { get; private set; }
    private double _left;
    private ulong _tracked;
    private readonly PhysicsRayQueryParameters3D _query = new();

    public bool Stimulus(Vector3 source, float intensity = 1)
    {
        if (!source.IsFinite() || !float.IsFinite(intensity) || intensity <= 0 ||
            GlobalPosition.DistanceTo(source) > HearingRadius * intensity)
            return false;
        EmitSignal(SignalName.Heard, source);
        return true;
    }

    private bool CanSee(Node3D target)
    {
        Vector3 offset = target.GlobalPosition - GlobalPosition;
        if (offset.LengthSquared() > Range * Range || offset.IsZeroApprox())
            return false;
        float alignment = -GlobalBasis.Z.Normalized().Dot(offset.Normalized());
        if (alignment < Mathf.Cos(Mathf.DegToRad(FieldOfView * 0.5f)))
            return false;
        _query.From = GlobalPosition;
        _query.To = target.GlobalPosition;
        _query.CollisionMask = Occluders;
        var hit = GetWorld3D().DirectSpaceState.IntersectRay(_query);
        if (hit.Count == 0)
            return true;
        return hit["collider"].AsGodotObject() is Node node && (node == target || target.IsAncestorOf(node));
    }

    public override void _PhysicsProcess(double delta)
    {
        Node3D? target = Target;
        bool valid = IsInstanceValid(target) && target!.IsInsideTree();
        InSight = valid && CanSee(target!);
        if (Tracking && (!valid || _tracked != target!.GetInstanceId() || (!InSight && (_left -= delta) <= 0)))
        {
            Tracking = false;
            EmitSignal(SignalName.Forgotten);
        }
        if (!InSight)
            return;
        LastKnown = target!.GlobalPosition;
        _left = MemorySeconds;
        if (!Tracking)
        {
            Tracking = true;
            _tracked = target.GetInstanceId();
            EmitSignal(SignalName.Acquired, target);
        }
    }
}
