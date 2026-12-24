# Object workflow: engineering questions before adoption

Baseline `42ffbe212573c35e0b44bfcedfb9275c22a3b8ae`; 14637 tracked paths. Follow the registration and runtime map in REBOT_ARCHITECTURE.md. This is a questionnaire, **not approved ADRs**. Recommendations are reversible prototypes unless noted. No implicit asset migration or project format change.

## Batch 1 — documents and compatibility

| Decision question | Current contract | Alternative and trade-off | Recommendation / risk / authority |
|---|---|---|---|
| 1. Which identity owns transform and lifetime? | SceneTree owns attached Node3D hierarchies; ObjectID resolves live instances. | Detached entities need transform sync, reference remapping and a second deletion order. | Specialize Node3D for new objects. Owner approval before making this the default root. |
| 2. How should components compose? | Native functions are nodes; RebotBehaviour is a managed child. | Flat records improve iteration but lose inherited scripting and inspector behavior. | Direct children within explicit entity boundaries. Do not infer roles in old scenes. Opt-in. |
| 3. Where is persistent state? | PackedScene walks the ownership boundary, not just parentage. | New serializer could decouple formats but breaks overrides and tooling. | Keep standard owner and serialization. Require round trips; changing format requires owner. |
| 4. Can existing worlds be converted automatically? | NodePaths, tracks, owners and inherited overrides depend on hierarchy. | Wrapping or flattening changes path semantics. | Keep originals intact. Use instance wrappers in new files. Owner approval required before bulk migration or legacy removal. |
| 5. Which dock is authoritative? | EditorDockManager, SceneTreeDock, EditorSelection, EditorInspector and undo manager share state. | Custom independent selection risks stale references. | Add component commands alongside existing hierarchy; no replacement until owner approves a default layout. |

## Batch 2 — runtime boundaries

| Decision question | Current contract | Alternative and trade-off | Recommendation / risk / authority |
|---|---|---|---|
| 6. Does a renderer component own GPU memory? | MeshInstance3D submits resources to RenderingServer and RenderingDevice. | Parallel GPU ownership duplicates fences and disposal. | Keep server RIDs internal; use native components. No backend replacement. |
| 7. Which transform wins during physics? | PhysicsBody3D drives its own world pose; 2D and 3D servers are separate. | Writing back to a parent can double transforms and invalidate interpolation. | Keep dynamics authoritative on bodies; do not pretend an outer transform follows a simulated child. Owner approval before changing body semantics or clocks. |
| 8. How do managed scripts cross the ABI? | ClassDB glue and Rebot.SDK use native object IDs and callbacks. | Extra wrappers simplify names but create competing lifetimes. | Use generated types and optional typed helpers, test against regenerated glue. No raw pointers. |
| 9. What identifies a moved asset? | EditorFileSystem import state and ResourceUID identify supported resources. | Path-only indices break moves; parallel IDs need reconciliation. | Keep UIDs, test the importer and move workflow separately. No replacement database. |
| 10. How should nested prefab edits propagate? | PackedScene instance state records overrides. | Flattening eases editing but loses dependency links. | Keep instance boundaries. Explicit owner approval before automated write-back to shared source assets. |

## Batch 3 — operational gates

| Decision question | Current contract | Alternative and trade-off | Recommendation / risk / authority |
|---|---|---|---|
| 11. What owns loaded data? | RefCounted resources and ResourceLoader cache; nodes own children. | Global strong component cache risks stale references. | Lookup from actual children; no global retention. |
| 12. Which platforms qualify? | Windows CPU PhysX build, other desktop smoke workflows. | Claiming all SDK targets conflates upstream and product support. | Require native execution per platform. Owner decides narrower matrix, not an automatic waiver. |
| 13. When to index components? | Direct traversal is linear and allocation-free for first hit. | Index speeds reads but adds invalidation on scene edits and reload. | Measure large hierarchies before adding caches. |
| 14. What can ship? | SHA-pinned PhysX CPU, managed packages, no signed approval list. | CUDA/Blast increase distribution and driver obligations. | No new dependency; legal owner must approve exact bytes before publication. |
| 15. Which branch is promoted? | feature/production-tools separate from master. | Early merge broadens exposure and rollback cost. | Require all mandatory gates, reviewed release sign-off and verified push. No automatic promotion on build success. |
