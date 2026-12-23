# Rebot changes

## Unreleased

- Established the source baseline, compatibility decisions, build prerequisites and dependency-ordered roadmap. See [validation status](REBOT_DEVELOPMENT_STATUS.md). Upstream history and changelog are retained.
- Added a managed-build new-project preference for C# in the script dialog, with remembered selections and GDScript fallback.
- New C# solutions opt in to source-level `RebotEngine.RebotBehaviour` via the bundled project SDK. Added native priority mapping, eight lifecycle hooks and activation-aware deferred LateUpdate.
- Added RebotField, RebotHeader and RebotRange metadata generation, including error REB0101 for invalid ranges.
- Added a throwaway-project integration runner for the actual editor, build pipeline and headless scene. See [usage and build instructions](REBOT_CSHARP.md).
