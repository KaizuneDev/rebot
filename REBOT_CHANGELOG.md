# Rebot changes

## Unreleased

- Established the source baseline, compatibility decisions, build prerequisites and dependency-ordered roadmap. See [validation status](REBOT_DEVELOPMENT_STATUS.md). Upstream history and changelog are retained.
- Added a managed-build new-project preference for C# in the script dialog, with remembered selections and GDScript fallback.
- New C# solutions opt in to source-level `RebotEngine.RebotBehaviour` via the bundled project SDK. Added native priority mapping, eight lifecycle hooks and activation-aware deferred LateUpdate.
- Added RebotField, RebotHeader and RebotRange metadata generation, including error REB0101 for invalid ranges.
- Added a throwaway-project integration runner for the actual editor, build pipeline and headless scene. See [usage and build instructions](REBOT_CSHARP.md).

## Milestone 8 • private preview

- Separated the SDK, engine, editor and generator NuGet identities. Added ten conditional script templates.
- Introduced Rebot Windows artwork and the Night theme; kept the core ABI, resource types and credits intact.
- Added Relay, a four-lane experimental Timeline dock, Signal Run and an automated Inspector/export check. See the [milestone results](REBOT_MILESTONE_8.md).
