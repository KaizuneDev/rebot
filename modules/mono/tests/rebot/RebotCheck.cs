using System;
using System.Linq;
using System.Threading.Tasks;
using Godot;
using RebotEngine;
using Stopwatch = System.Diagnostics.Stopwatch;
using static RebotProbe;

public partial class RebotCheck : Node
{
    private static void Require(bool condition, string message)
    {
        if (!condition)
            throw new InvalidOperationException($"{message}: {string.Join(", ", Trace)}");
    }

    private async Task Frames(int count)
    {
        for (int i = 0; i < count; ++i)
            await ToSignal(GetTree(), SceneTree.SignalName.ProcessFrame);
    }

    private partial class Counter : RebotBehaviour
    {
        internal int Ticks;
        public override void LateUpdate(float deltaTime) => Ticks++;
    }

    // Smoke measurement, not a stable performance gate. Include the harness in
    // all three measurements to expose the cost of waiting for frame signals.
    private async Task Measure(string label)
    {
        await Frames(10);
        var samples = new double[90];
        long initial = GC.GetAllocatedBytesForCurrentThread();
        long previous = Stopwatch.GetTimestamp();
        for (int i = 0; i < samples.Length; ++i)
        {
            await ToSignal(GetTree(), SceneTree.SignalName.ProcessFrame);
            long now = Stopwatch.GetTimestamp();
            samples[i] = Stopwatch.GetElapsedTime(previous, now).TotalMilliseconds;
            previous = now;
        }

        long bytes = GC.GetAllocatedBytesForCurrentThread() - initial;
        Array.Sort(samples);
        GD.Print(FormattableString.Invariant(
            $"REBOT: {label} p50={samples[44]:F3}ms p95={samples[85]:F3}ms main-thread bytes/frame={bytes / samples.Length}"));
    }

    private async Task MeasureCallbacks()
    {
        await Measure("baseline");
        var counters = new Counter[256];
        for (int i = 0; i < counters.Length; ++i)
        {
            counters[i] = new Counter();
            AddChild(counters[i]);
        }

        await Measure("256 enabled");
        Require(counters.All(c => c.Ticks == 100), "one late callback per warmup/measured frame");
        foreach (var counter in counters)
            counter.Enabled = false;
        await Measure("256 disabled");
        Require(counters.All(c => c.Ticks == 100), "disabled counters stop");
    }

    public override async void _Ready()
    {
        try
        {
            var off = GetNode<RebotProbe>("Off");
            Require(off.Lives == 7 && off.Speed == 8.25f && off.Level == 4, "serialized Inspector fields");
            var properties = off.GetPropertyList();
            var speed = properties.Single(p => p["name"].AsString() == "Speed");
            Require(speed["hint"].AsInt32() == (int)PropertyHint.Range &&
                speed["hint_string"].AsString() == "0,20,0.25", "range hint");
            Require(properties.Any(p => p["name"].AsString() == "Movement" &&
                (p["usage"].AsInt32() & (int)PropertyUsageFlags.Group) != 0), "Inspector header");
            Require(properties.Any(p => p["name"].AsString() == "_lives" &&
                (p["usage"].AsInt32() & (int)PropertyUsageFlags.Storage) != 0), "private field storage");
            Require(properties.Single(p => p["name"].AsString() == "Level")["hint_string"].AsString() == "0,10,1",
                "integer range with default step");

            var slow = new RebotProbe { Name = "Slow", ExecutionOrder = 10 };
            var fast = new RebotProbe { Name = "Fast", ExecutionOrder = -10 };
            AddChild(slow);
            AddChild(fast);
            await Frames(4);

            Require(!off.Enabled && !off.IsProcessing() && !off.IsPhysicsProcessing(), "serialized disabled state");
            Require(Trace.Count(e => e.StartsWith("Off:")) == 1 && Trace.Contains("Off:awake"), "disabled startup");
            Require(fast.Starts == 1 && fast.Updates > 0 && fast.FixedUpdates > 0, "start and ticks");
            Require(Trace.Where(e => e.StartsWith("Fast:")).Take(3).SequenceEqual(
                new[] { "Fast:awake", "Fast:enable", "Fast:start" }), "initialization order");
            Require(fast.LateUpdates == fast.Updates && fast.LastDelta > 0 && fast.LastDelta == fast.LateDelta, "late delta");
            Require(Trace.IndexOf("Fast:fixed") < Trace.IndexOf("Slow:fixed"), "physics priority");
            Require(Trace.Where(e => e.EndsWith(":late") || e.EndsWith(":update")).Take(4).SequenceEqual(
                new[] { "Fast:update", "Slow:update", "Fast:late", "Slow:late" }), "idle phase order");

            Trace.Clear();
            off.DisableInStart = true;
            off.Enabled = true;
            await Frames(2);
            Require(off.Starts == 1 && off.Updates == 0 && off.FixedUpdates == 0, "disable from Start");
            off.Enabled = true;
            await Frames(2);
            Require(off.Starts == 1 && off.Updates > 0 && off.FixedUpdates > 0, "re-enable without restart");
            off.Enabled = false;
            off.Enabled = false;
            Require(Trace.Count(e => e == "Off:disable") == 2, "idempotent disable");

            Trace.Clear();
            int previousLate = fast.LateUpdates;
            slow.DuringUpdate = _ => fast.Enabled = false;
            await Frames(2);
            Require(Trace.Contains("Fast:update") && fast.LateUpdates == previousLate, "cancel pending late work");
            slow.DuringUpdate = null;
            fast.Enabled = true;
            RemoveChild(fast);
            AddChild(fast);
            await Frames(2);
            Require(fast.Starts == 1 && !Trace.Contains("Fast:awake") && !Trace.Contains("Fast:destroy"), "re-entry lifetime");
            Require(fast.LateUpdates > previousLate, "resume after re-entry");

            Trace.Clear();
            fast.DuringUpdate = node => node.QueueFree();
            await Frames(2);
            Require(!GodotObject.IsInstanceValid(fast), "queued deletion");
            Require(Trace.Where(e => e.StartsWith("Fast:")).SequenceEqual(
                new[] { "Fast:update", "Fast:disable", "Fast:destroy" }), "teardown order");
            Trace.Clear();
            slow.Free();
            Require(Trace.SequenceEqual(new[] { "Slow:disable", "Slow:destroy" }), "immediate destruction");

            var host = new GameObject3D { Name = "Actor", Tag = "Probe", ObjectLayer = 8 };
            AddChild(host);
            var counter = new Counter();
            Require(host.AddComponent(counter) && !host.AddComponent(counter), "duplicate component ownership");
            Require(host.GetComponents().Count == 1 && host.GetComponent("Node") == counter, "managed lookup");
            await Frames(3);
            int beforePause = counter.Ticks;
            Require(beforePause > 0, "managed component did not start");
            host.Active = false;
            await Frames(3);
            Require(counter.Ticks == beforePause && counter.Enabled, "host disable must preserve local state");
            host.Active = true;
            await Frames(3);
            Require(counter.Ticks > beforePause, "host resume");
            host.SetComponentEnabled(counter, false);
            int beforeDisable = counter.Ticks;
            await Frames(2);
            Require(!host.IsComponentEnabled(counter) && counter.Ticks == beforeDisable, "component pause");
            host.SetComponentEnabled(counter, true);
            Require(host.DetachComponent(counter) && counter.GetParent() == null, "managed detach");
            Require(host.AddComponent(counter), "managed reattach");
            host.Free();
            Require(!GodotObject.IsInstanceValid(counter), "component lifetime");
            GD.Print("REBOT: GameObject managed ownership and activation passed");

            await MeasureCallbacks();
            GD.Print("REBOT: lifecycle checks passed");
            GetTree().Quit();
        }
        catch (Exception failure)
        {
            GD.PushError(failure.ToString());
            GetTree().Quit(1);
        }
    }
}
