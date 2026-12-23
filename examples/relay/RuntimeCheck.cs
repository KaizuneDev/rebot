using Godot;
using System;

// Opt-in integration exercise for the editor and the self-contained export.
public partial class RuntimeCheck : Node3D
{
    private readonly ENetMultiplayerPeer _server = new();
    private readonly ENetMultiplayerPeer[] _clients = { new(), new() };
    private readonly bool[] _sent = new bool[2];
    private readonly bool[] _received = new bool[2];
    private readonly Perception3D _sensor = new() { MemorySeconds = 0.08f };
    private readonly Node3D _target = new() { Position = new Vector3(0, 0, -6) };
    private readonly StaticBody3D _wall = new() { Position = new Vector3(5, 0, -3) };
    private int _tick, _seen, _forgotten, _heard;
    private readonly RigidBody3D _ball = new() { Position = new Vector3(10, 2, 0), ContactMonitor = true, MaxContactsReported = 4 };
    private bool _landed;

    private static void Check(bool condition, string message)
    {
        if (!condition)
            throw new InvalidOperationException(message);
    }

    public override void _Ready()
    {
        var ground = new StaticBody3D { Position = new Vector3(10, -0.5f, 0) };
        ground.AddChild(new CollisionShape3D { Shape = new BoxShape3D { Size = new Vector3(6, 1, 6) } });
        AddChild(ground);
        _ball.AddChild(new CollisionShape3D { Shape = new SphereShape3D { Radius = 0.4f } });
        _ball.BodyEntered += body => _landed |= body == ground;
        AddChild(_ball);
        AddChild(_target);
        _wall.AddChild(new CollisionShape3D { Shape = new BoxShape3D() });
        AddChild(_wall);
        _sensor.Target = _target;
        _sensor.Acquired += _ => _seen++;
        _sensor.Forgotten += () => _forgotten++;
        _sensor.Heard += _ => _heard++;
        AddChild(_sensor);
        _server.SetBindIP("127.0.0.1");
        Check(_server.CreateServer(0, 2) == Error.Ok, "ENet bind");
        foreach (var peer in _clients)
            Check(peer.CreateClient("127.0.0.1", _server.Host.GetLocalPort()) == Error.Ok, "ENet connect");
    }

    private void Exchange()
    {
        _server.Poll();
        while (_server.GetAvailablePacketCount() > 0)
        {
            int sender = _server.GetPacketPeer();
            byte[] state = _server.GetPacket();
            Check(state.Length == 2 && state[0] == 42, "snapshot");
            _server.SetTargetPeer(sender);
            Check(_server.PutPacket(state) == Error.Ok, "snapshot reply");
        }
        for (int i = 0; i < _clients.Length; i++)
        {
            var peer = _clients[i];
            peer.Poll();
            if (peer.GetConnectionStatus() != MultiplayerPeer.ConnectionStatus.Connected)
                continue;
            if (!_sent[i])
            {
                peer.SetTargetPeer(1);
                Check(peer.PutPacket(new byte[] { 42, (byte)i }) == Error.Ok, "snapshot send");
                _sent[i] = true;
            }
            if (peer.GetAvailablePacketCount() > 0)
            {
                var ack = peer.GetPacket();
                Check(ack.Length == 2 && ack[0] == 42 && ack[1] == i, "wrong peer");
                _received[i] = true;
            }
        }
    }

    public override void _PhysicsProcess(double delta)
    {
        try
        {
            Exchange();
            switch (++_tick)
            {
                case 4:
                    Check(_sensor.InSight && _seen == 1, "initial sight");
                    _wall.Position = new Vector3(0, 0, -3);
                    break;
                case 7:
                    Check(!_sensor.InSight && _sensor.Tracking, "occlusion memory");
                    break;
                case 14:
                    Check(!_sensor.Tracking && _forgotten == 1, "forget");
                    _target.Position = new Vector3(4, 0, 2);
                    _wall.Position = new Vector3(5, 0, -3);
                    break;
                case 17:
                    Check(!_sensor.InSight && _sensor.Stimulus(_target.Position) && _heard == 1, "hearing outside FOV");
                    Check(!_sensor.Stimulus(Vector3.Up * 30), "hearing limit");
                    _target.Position = new Vector3(0, 0, -6);
                    break;
            }
            if (_tick > 90 && _received[0] && _received[1])
            {
                Check(_sensor.InSight && _seen == 2, "reacquire");
                Check(_landed && Mathf.Abs(_ball.Position.Y - 0.4f) < 0.06f, "rigid body contact and synchronized height");
                GD.Print($"REBOT_BODY_OK height={_ball.Position.Y}");
                GD.Print("REBOT_RUNTIME_OK sight=2 occluded=1 forgotten=1 hearing=1 enet_clients=2 replies=2");
                GetTree().Quit();
            }
            Check(_tick < 240, "ENet timeout");
        }
        catch (Exception e)
        {
            GD.PushError(e.ToString());
            GetTree().Quit(1);
        }
    }

    public override void _ExitTree()
    {
        foreach (var peer in _clients)
            peer.Close();
        _server.Close();
    }
}
