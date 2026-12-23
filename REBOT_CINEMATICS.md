# Timeline and offline images | experimental

Use the Relay project. The Timeline dock edits real cue lists, with snapping, locking and undo. The cut track alternates between Wide and Detail. Events fire only while crossing a cue, not on a state seek. A single sound player is not polyphony or sample-accurate mixing.

For offline rendering in a graphical session, select the saved scene and Render PNG in the dock. Choose a parent folder outside source assets. The saved scene launches in a separate player process. Completion requires the job record, not just a folder. Scene modifications must be saved first. To submit several ranges, run from the repository root in PowerShell using a new directory:

```powershell
$dest = Join-Path $PWD 'bin\NewShots'
& .\bin\RelayEvolution\Relay.console.exe --rendering-method forward_plus --rendering-driver vulkan --resolution 1280x720 --audio-driver Dummy -- "--render-dir=$dest" --shot=47:48:cuts --shot=47:47:wide --shot=48:48:detail
```

Ranges are inclusive at the authored rate. Without any shots the whole duration renders using cuts. Each job gets its own folder, with six-digit source-frame numbers. Do not resize the window during rendering. No headless dummy output. `complete.json` records the size, fps, jobs and frame count. Incomplete directories are retained for diagnosis, not overwritten or resumed.

The queue pauses simulation, seeks animation/cameras and reads the viewport after draw. This intentionally excludes gameplay events, event-driven tweens and audio; no guarantee for time-dependent shaders, temporal accumulation or arbitrary physics. No EXR passes, synchronized WAV, video encoder, cancellation UI, nested graph or recovery yet. The regression compares PNG bytes between repeated cut ranges and separate cameras on this machine only.
