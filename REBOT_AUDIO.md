# Audio and video | timing contract

`servers/audio/audio_server.cpp` runs the driver mix and bus effects. `scene/audio/` provides players and `editor/audio/` bus and waveform tools. Keep the mix callback independent of editor locks, decoding, file I/O and managed callbacks. Queue bounded automation commands keyed by sample position. Inspect clipping, underruns, latency and bus routing before snapshots, voice virtualization, convolution and spatial extensions.

`scene/resources/video_stream.cpp` separates the stream resource from playback. `scene/gui/video_stream_player.cpp` connects texture updates, seeks and audio mixing. Retain the Theora module. A new backend must advertise container, codec, pixel format, seekability, software and hardware availability separately. Probe actual streams, not file extensions. Evaluate FFmpeg, libVLC and GStreamer independently; no universal codec promise or binary bundling.

Use presentation timestamps and an audio sample clock for playback. Seek increments a generation ID, drops stale frames, decodes forward from a keyframe and repositions subtitles. Offline capture consumes a deterministic frame interval, never a wall-clock timeout. Test variable-rate input, silent streams, delayed starts, end padding, missing codec and forced software mode. Compare audio impulse positions to the authored frame boundaries for long sequences.

## Offline rendering boundary

Relay runtime tests verify a stream starts. The PNG queue intentionally uses state seeks with no cue side effects and the editor launches it with Dummy audio. No PCM, synchronization, perceptual quality or output-device claim. Multiple crossed strikes on one player still retrigger rather than mix.
