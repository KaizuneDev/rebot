using System;
using System.Collections.Generic;
using RebotEngine;

public partial class RebotProbe : RebotBehaviour
{
    [RebotHeader("Movement")]
    [RebotRange(0, 20, 0.25)]
    public float Speed { get; set; } = 5;

    [RebotField]
    private int _lives = 3;
    internal int Lives => _lives;

    [RebotField, RebotRange(0, 10)]
    public int Level { get; set; }

    internal static readonly List<string> Trace = new();
    internal Action<RebotProbe> DuringUpdate;
    internal bool DisableInStart;
    internal int Starts;
    internal int Updates;
    internal int LateUpdates;
    internal int FixedUpdates;
    internal float LastDelta;
    internal float LateDelta;

    private void Record(string phase) => Trace.Add($"{Name}:{phase}");

    public override void Awake() => Record("awake");
    public override void OnEnable() => Record("enable");
    public override void OnDisable() => Record("disable");
    public override void OnDestroy() => Record("destroy");

    public override void Start()
    {
        Record("start");
        Starts++;
        if (DisableInStart)
            Enabled = false;
    }

    public override void FixedUpdate(float fixedDeltaTime)
    {
        FixedUpdates++;
        Record("fixed");
    }

    public override void Update(float deltaTime)
    {
        Updates++;
        LastDelta = deltaTime;
        Record("update");
        DuringUpdate?.Invoke(this);
    }

    public override void LateUpdate(float deltaTime)
    {
        LateUpdates++;
        LateDelta = deltaTime;
        Record("late");
    }
}
