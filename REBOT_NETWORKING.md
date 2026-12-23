# Multiplayer | transport and authority

`scene/main/multiplayer_api.cpp` and `modules/multiplayer/scene_multiplayer.cpp` separate scene replication, RPC and peer transport. Preserve ENet, WebSocket, WebRTC, TCP and UDP APIs. `modules/webrtc/webrtc_peer_connection.cpp` has a JS implementation for web and a default-extension path elsewhere: native WebRTC without a separately installed provider is not established here.

Build a session layer with explicit direct, host and server modes. Keep signaling and authenticated lobby membership outside the transport. Try ICE with configurable STUN/TURN, bound reconnection attempts, assign a new session epoch on replacement and discard stale snapshots. A bundled native provider requires per-platform CI, license review and browser data-channel interoperability tests. Never ship relay credentials in projects.

Start with spawn, ownership transfer and despawn over ENet. Validate sender, ownership, size, type and sequence before applying state. Pure P2P cannot provide authoritative cheat protection. Add prediction, reconciliation and interpolation only after loss, duplication, reconnect and clock-skew fixtures exist. Log bytes by channel, RTT, jitter and correction counts without private payloads. Rollback needs explicit deterministic simulation scope.

## Verification boundary

The Windows Relay verifier checks two in-process loopback ENet clients and two replies, both in the editor runtime and exported game. Not a test of inter-host connectivity, packet impairment, authority, rollback, signaling, ICE, TURN or native WebRTC.
