# Asset pipeline | functional with limitations

In the Relay project open the command palette, Rebot / Show Assets. Filter by path/type, choose Favorites or a category, select a file, drag it to the editor or activate to open. The details view reads raw dependencies on selection, resolves known UIDs and reports missing paths. For example select Chime.wav and activate Relay.tscn in Direct users. The dock selects the referring scene without opening it. Favorites use project metadata.

EditorFileSystem owns import state and persistent filesystem cache. `get_file_dependencies(idx)` exposes its existing cached paths to editor scripts. The dock inverts these paths into a unique map from target to referring files. It yields after a 1.5 ms traversal budget, abandons stale generations after a rescan and swaps the finished inventory and map together. The budget is cooperative, not a worst-case latency guarantee. Old editors without the method retain forward inspection only.

Unregistered UIDs can be omitted by the cache. Direct users are not proof that a file can be safely removed: dynamic loads, external identifiers and strings may create additional users. No deletion automation. No new USD importer, versioned bundles, per-resource history, content hashing or streaming budget is implemented here.
