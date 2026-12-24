# Audio and video | timing contract

`servers/audio/audio_server.cpp` runs the driver mix and bus effects. `scene/audio/` provides players and `editor/audio/` bus and waveform tools. Keep the mix callback independent of editor locks, decoding, file I/O and managed callbacks. Queue bounded automation commands keyed by sample position. Inspect clipping, underruns, latency and bus routing before snapshots, voice virtualization, convolution and spatial extensions.

`scene/resources/video_stream.cpp` separates the stream resource from playback. `scene/gui/video_stream_player.cpp` connects texture updates, seeks and audio mixing. Retain the Theora module. A new backend must advertise container, codec, pixel format, seekability, software and hardware availability separately. Probe actual streams, not file extensions. Evaluate FFmpeg, libVLC and GStreamer independently; no universal codec promise or binary bundling.

Use presentation timestamps and an audio sample clock for playback. Seek increments a generation ID, drops stale frames, decodes forward from a keyframe and repositions subtitles. Offline capture consumes a deterministic frame interval, never a wall-clock timeout. Test variable-rate input, silent streams, delayed starts, end padding, missing codec and forced software mode. Compare audio impulse positions to the authored frame boundaries for long sequences.

## Mixer

`servers/audio/rebot_mix_kernel.h` holds the sample loops (`rebot::audio`): ramps, peaks, tail fades and PCM conversion on plain buffers. `AudioServer` keeps its public API and splits a block into solo routing, playbacks, effects and buses. Bus format, layouts and effects are unchanged.

`tests/servers/test_rebot_audio_mixer.cpp` drives the real server on the dummy driver without its thread. The first three rows were also run against the previous mixer and failed there.

| Behavior | Previous mixer | Current mixer |
|---|---|---|
| Muting a bus at 0.5 output | Falls to 0 in one sample | Ramps over 512 frames, largest step below 0.002 |
| Solo on a bus routed through another bus | Silence | Audible, other buses muted |
| One filtered playback on two buses | Shared filter state, error up to 0.131 | Filtered once, error below 0.0001 |
| More than six buses for one playback | Wrote past the array | Rejected with an error |
| NaN sample | Undefined integer conversion | Silence |

`add_bus`, `move_bus` and `set_bus_send` now take the driver lock, because the audio thread reads the same lists. There is no stress test for that race. Impulses placed at 24 fps picture boundaries stay sample accurate over 96 frames with uneven driver requests, at a constant 64 frame offset from the fade-out lookahead.

## Offline rendering boundary

Relay runtime tests verify a stream starts. The PNG queue intentionally uses state seeks with no cue side effects and the editor launches it with Dummy audio. The mixer tests above check PCM and cue positions on the dummy driver only. No perceptual quality or output-device claim. Multiple crossed strikes on one player still retrigger rather than mix.
