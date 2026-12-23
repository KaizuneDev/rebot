# AI | two trust boundaries

**Runtime**: use `servers/navigation_2d`, `servers/navigation_3d`, the navigation modules and native physics queries. Sample candidates by range, team and field of view, then budget line-of-sight tests per tick. Store timestamped stimuli by ObjectID, expire stale entities and order equal scores deterministically. A typed blackboard feeds a decision graph or C# callback. Verify occlusion, disappearance, memory expiry, pause and path failures. No second navigation engine.

**Training**: keep Python out of the player and engine process. A separate developer-only trainer connects to an explicitly enabled local bridge. Negotiate a schema version, observation/action bounds, seed, agent IDs, episode and step counters. Reject malformed or oversized input, apply a timeout, and test reset/replay before PPO, SAC, imitation and self-play. Never accept executable scripts or arbitrary paths from the wire.

Investigate a restricted model import and inference backend separately: validate tensor shapes, operators, memory limits and model provenance. Compare reference observations and local inference numerically in a Python-free exported game. Checkpointing and training metrics belong to the external tool. No training service, models or inference runtime bundled.

## Population milestone

[AgentField](REBOT_WORLD_PRODUCTION.md) exercises dense scheduling and proximity-based simulation LOD. Its analytic wave is a rendering fixture, not trained behavior or pathfinding. Separate managed runtime assertions check two sight detections, occlusion, forgetting and hearing in both Relay and the exported Windows game.
