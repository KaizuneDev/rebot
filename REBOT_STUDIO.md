# Animation Studio | authoring and production

Preserve EditorMainScreen, EditorDockManager, EditorPlugin, command palette, inspector and asset dock. A workspace preset should map stable plugin IDs to restoreable layouts and shortcuts, not duplicate scenes or create controls for missing tools. Save prior layout, focus, selected bindings and playhead. Start with game and animation layouts, then 2D, 3D, cinematic, VFX, AI and audio. Validate undo and multi-window restore with a missing optional plugin.

## Sequence contract (proposed)

Use a versioned Resource for frame rate, duration, tracks and nested sequence references. Separate per-scene bindings from reusable clips. Times are integer frames at 24, 25, 30, 48, 50 or 60 fps; intervals include their start and exclude their end. Derive sample boundaries from absolute frame numbers using integer division, not repeated floating-point increments. Detect cycles and missing references before play. Locks restrict editing; mutes restrict evaluation.

Evaluate active bindings, motion and camera choice before output; keep event crossing separate from state sampling. A seek samples pose, active camera and subtitle without running gameplay events. Forward playback emits each crossing once, with explicit loop and reverse policies. Offline rendering uses the same evaluator. Begin with two cameras, an animation, dialogue and a hard cut; require identical results for direct seek and replay before adding blends, automation, VFX, video, procedural and script tracks.

`servers/movie_writer/` already provides capture and PNG/WAV output. MJPEG and OGV writers live in modules. First queue jobs should snapshot scene UID, timeline revision, frame range, resolution, color settings, output path and render profile. Write frames atomically, support cancellation/resume, verify frame count, sample count and missing assets. Add EXR and encoded delivery only with validated color handling and codec review. This is a design, not a working workspace or queue.
