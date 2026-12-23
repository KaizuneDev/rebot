using System;
using Godot;
using RebotEngine;

// The sample and the exported-game check use the same loaded resources and evaluator.
public partial class Relay : RebotBehaviour
{
    [RebotHeader("Signal response")]
    [RebotRange(0, 10, 0.1)] public float Pulse { get; set; } = 2;

    private Node _sequence = null!;
    private int _events;
    private readonly System.Collections.Generic.List<int> _markerFrames = new();

    public override void Awake()
    {
        _sequence = GetNode("Sequence");
        _sequence.Connect("marker_reached", Callable.From<int>(OnMarker));
    }

    private void OnMarker(int frame)
    {
        _events++;
        _markerFrames.Add(frame);
        GD.Print($"Relay signal {frame}: pulse {Pulse}");
        var ring = GetNode<Node3D>("Rig/Signal");
        ring.Visible = true;
        ring.Scale = Vector3.One;
        var tween = ring.CreateTween();
        tween.TweenProperty(ring, "scale", Vector3.One * (1 + Pulse), 0.5);
        tween.TweenCallback(Callable.From(() => ring.Visible = false));
    }

    public override void Start()
    {
        var arguments = OS.GetCmdlineUserArgs();
        if (Array.IndexOf(arguments, "--lab") >= 0 || Array.IndexOf(arguments, "--verify-lab") >= 0)
        {
            Enabled = false;
            GetTree().CallDeferred(SceneTree.MethodName.ChangeSceneToFile, "res://BenchmarkLab.tscn");
            return;
        }
        if (Array.IndexOf(arguments, "--verify-runtime") >= 0)
        {
            AddChild(new RuntimeCheck());
            return;
        }
        if (Array.IndexOf(arguments, "--verify-2d") >= 0)
        {
            // Export templates do not accept scene-path overrides. Use the game transition.
            Enabled = false;
            GetTree().CallDeferred(SceneTree.MethodName.ChangeSceneToFile, "res://SignalRun.tscn");
            return;
        }
        if (Array.IndexOf(arguments, "--verify") < 0)
            return;
        try
        {
            Verify();
            GD.Print("REBOT_RELAY_OK managed=loaded passes=2 frames=96 cuts=2 events=2 audio=started");
            GetTree().Quit();
        }
        catch (Exception failure)
        {
            GD.PushError(failure.ToString());
            GetTree().Quit(1);
        }
    }

    public override void Update(float deltaTime)
    {
        if (Input.IsKeyPressed(Key.F4))
        {
            GetTree().ChangeSceneToFile("res://BenchmarkLab.tscn");
            return;
        }
        if (Input.IsActionJustPressed("ui_cancel"))
        {
            GetTree().ChangeSceneToFile("res://SignalRun.tscn");
            return;
        }
        if (Input.IsActionJustPressed("ui_accept"))
            _sequence.Call("restart");
    }

    private static void Require(bool ok, string check)
    {
        if (!ok)
            throw new InvalidOperationException(check);
    }

    private void Verify()
    {
        Require(_sequence.Call("is_bound").AsBool(), "missing sequence resource");
        var wide = GetNode<Camera3D>("Wide");
        var detail = GetNode<Camera3D>("Detail");
        var rig = GetNode<Node3D>("Rig");
        var sound = GetNode<AudioStreamPlayer>("Chime");
        var reference = new Transform3D[96];
        for (int pass = 0; pass < 2; ++pass)
        {
            _sequence.Call("restart");
            for (int frame = 0; frame < 96; ++frame)
            {
                _sequence.Call("advance_to", frame);
                Require(_sequence.Get("frame").AsInt32() == frame, "frame index");
                Require(GetViewport().GetCamera3D() == (frame < 48 ? wide : detail), "actual viewport camera");
                if (frame == 24)
                    Require(sound.Playing && sound.Stream.GetLength() > 0, "audio cue");
                Require(_events == pass + (frame >= 60 ? 1 : 0), "signal crossing");
                if (pass == 0)
                    reference[frame] = rig.Transform;
                else
                    Require(rig.Transform.IsEqualApprox(reference[frame]), "frame repeatability");
            }
        }
        Require(!reference[0].IsEqualApprox(reference[24]), "animated rig did not move");
        _sequence.Call("seek_frame", 17);
        _sequence.Call("seek_frame", 75);
        Require(rig.Transform.IsEqualApprox(reference[75]) && _events == 2 && !sound.Playing, "silent seek");

        _sequence.Set("cuts", new int[] { 80, 12, 48 });
        _sequence.Set("markers", new int[] { 89, 12, 12, 60, -1, 97 });
        _sequence.Set("strikes", new int[] { 7, 48 });
        _markerFrames.Clear();
        _sequence.Call("restart");
        _sequence.Call("advance_to", 7);
        Require(sound.Playing, "additional audio strike");
        _sequence.Call("advance_to", 92);
        Require(string.Join(",", _markerFrames) == "12,60,89", "crossed cues and duplicates");
        foreach (int index in new int[] { 80, 47, 48, 11, 12 })
        {
            _sequence.Call("seek_frame", index);
            Require(GetViewport().GetCamera3D() == (index is >= 12 and < 48 or >= 80 ? detail : wide), "cut parity");
        }
        _sequence.Set("mute_audio", true);
        _sequence.Set("mute_events", true);
        _sequence.Set("loop", true);
        _sequence.Call("restart");
        _sequence.Call("_process", 8.5);
        Require(_sequence.Get("frame").AsInt32() == 12 && !sound.Playing && _markerFrames.Count == 3, "loop and mute");
        GD.Print("REBOT_MULTICUE_OK loops=2 markers=3 seeks=5 cuts=3 mute=ok");
    }
}
