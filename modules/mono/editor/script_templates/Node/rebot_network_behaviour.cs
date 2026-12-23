// meta-name: Rebot | Network Behaviour
// meta-description: Subscribe to the current multiplayer peer lifecycle while enabled. Requires Rebot.SDK with behaviours enabled.
// meta-space-indent: 4

using _BINDINGS_NAMESPACE_;
using RebotEngine;

public partial class _CLASS_ : RebotBehaviour
{
    public override void OnEnable()
    {
        Multiplayer.PeerConnected += OnPeerJoined;
    }

    public override void OnDisable()
    {
        Multiplayer.PeerConnected -= OnPeerJoined;
    }

    private void OnPeerJoined(long id) => GD.Print($"Connected peer {id}");
}
