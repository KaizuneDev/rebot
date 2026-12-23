using System;
using Godot;

// Slot handles survive dense storage compaction; generation rejects stale references.
public sealed class AgentField
{
    public readonly record struct Handle(int Slot, long Generation);
    private readonly int[] _slots, _dense;
    private readonly long[] _generation;
    private readonly Vector3[] _positions, _origins;
    private readonly float[] _phase;
    public int Count { get; private set; }
    public ReadOnlySpan<Vector3> Positions => _positions.AsSpan(0, Count);

    public AgentField(int capacity)
    {
        _slots = new int[capacity];
        _dense = new int[capacity];
        _generation = new long[capacity];
        _positions = new Vector3[capacity];
        _origins = new Vector3[capacity];
        _phase = new float[capacity];
        for (int i = 0; i < capacity; ++i)
        {
            _slots[i] = i;
            _dense[i] = -1;
        }
    }

    public Handle Spawn(Vector3 origin)
    {
        if (Count == _slots.Length || !origin.IsFinite())
            throw new InvalidOperationException("Invalid position or agent pool full");
        int index = Count++;
        int slot = _slots[index];
        _dense[slot] = index;
        _positions[index] = _origins[index] = origin;
        _phase[index] = origin.X * 0.31f + origin.Z * 0.47f;
        return new Handle(slot, ++_generation[slot]);
    }

    private int Resolve(Handle key) => (uint)key.Slot < (uint)_slots.Length &&
        _generation[key.Slot] == key.Generation ? _dense[key.Slot] : -1;

    public bool Despawn(Handle key)
    {
        int i = Resolve(key);
        if (i < 0)
            return false;
        int last = --Count;
        _positions[i] = _positions[last];
        _origins[i] = _origins[last];
        _phase[i] = _phase[last];
        _slots[i] = _slots[last];
        _dense[_slots[i]] = i;
        _slots[last] = key.Slot;
        _dense[key.Slot] = -1;
        return true;
    }

    public bool Present(Handle key, Node3D target)
    {
        int i = Resolve(key);
        if (i < 0 || !GodotObject.IsInstanceValid(target) || !target.IsInsideTree())
            return false;
        target.GlobalPosition = _positions[i];
        return true;
    }

    // Evaluation is a function of simulation time, not accumulated LOD deltas.
    public void Simulate(double seconds, ulong tick, Vector3 observer)
    {
        for (int i = 0; i < Count; i++)
        {
            var origin = _origins[i];
            if (origin.DistanceSquaredTo(observer) > 900 && ((tick + (ulong)_slots[i]) & 3) != 0)
                continue;
            var (s, c) = MathF.SinCos(_phase[i] + (float)seconds * 1.7f);
            _positions[i] = origin + new Vector3(c * 0.19f, s * 0.52f, s * 0.19f);
        }
    }
}

public partial class CrowdSimulation : Node3D
{
    [Export(PropertyHint.Range, "8,128,1")] public int Side { get; set; } = 64;
    private AgentField _agents = null!;
    private AgentField.Handle _leader;
    private Node3D _beacon = null!;
    private Camera3D _camera = null!;
    private double _time;
    private ulong _tick;
    public int Population() => _agents.Count;
    public Vector3[] Snapshot() => _agents.Positions.ToArray();

    public override void _Ready()
    {
        int width = Math.Clamp(Side, 8, 128);
        _beacon = GetNode<Node3D>("../Beacon");
        _camera = GetNode<Camera3D>("../View");
        _agents = new AgentField(width * width);
        var retired = _agents.Spawn(_beacon.GlobalPosition);
        var moved = _agents.Spawn(Vector3.Zero);
        if (!_agents.Despawn(retired) || !_agents.Present(moved, _beacon) ||
            !_agents.Despawn(moved) || _agents.Despawn(moved))
            throw new InvalidOperationException("Agent compaction failed");
        for (int i = 0; i < width * width; i++)
        {
            var key = _agents.Spawn(new Vector3(i % width - width / 2, 1, i / width - width / 2));
            if (i == width * width / 2 + width / 2)
                _leader = key;
        }
        if (_agents.Present(retired, _beacon) || !_agents.Present(_leader, _beacon))
            throw new InvalidOperationException("Agent generation check failed");
    }

    public override void _PhysicsProcess(double delta)
    {
        _time += delta;
        _agents.Simulate(_time, ++_tick, _camera.GlobalPosition);
        _agents.Present(_leader, _beacon);
    }
}
