@tool
extends Node
## Frame-addressed animation with reversible camera state and forward-only cues.
## Scrubbing samples state only. Forward motion delivers each crossed cue once.

signal marker_reached(frame: int)

@export_enum("24:24", "25:25", "30:30", "48:48", "50:50", "60:60") var fps: int = 24
@export_range(2, 36000) var duration: int = 96
@export_range(0, 35999) var cut_frame: int = 48
@export_range(0, 35999) var sound_frame: int = 24
@export_range(0, 35999) var event_frame: int = 60
@export var clip: StringName = &"Orbit"
@export var motion: AnimationPlayer
@export var wide: Camera3D
@export var detail: Camera3D
@export var audio: AudioStreamPlayer
@export_group("Additional cues")
@export var cuts := PackedInt32Array()
@export var strikes := PackedInt32Array()
@export var markers := PackedInt32Array()
@export var mute_audio := false
@export var mute_events := false
@export var loop := false
@export_range(1, 60) var snap_frames := 1
@export_flags("Cut", "Sound", "Event") var locked: int = 0

var frame := -1
var playing := false
var _origin := 0
var _elapsed := 0.0


func is_bound() -> bool:
	return (is_instance_valid(motion) and motion.has_animation(clip)
			and is_instance_valid(wide) and is_instance_valid(detail)
			and is_instance_valid(audio) and audio.stream != null and fps > 0 and duration >= 2)


func _ready() -> void:
	if not Engine.is_editor_hint():
		for argument in OS.get_cmdline_user_args():
			if argument.begins_with("--render-dir="):
				preload("shot_queue.gd").render.call_deferred(self, argument.trim_prefix("--render-dir="))
				return
		restart()


func pause() -> void:
	playing = false
	if is_instance_valid(audio):
		audio.stop()


func seek_frame(target: int) -> void:
	pause()
	if is_bound():
		_sample(clampi(target, 0, duration - 1))


func restart() -> void:
	pause()
	if not is_bound():
		push_error("Rebot Timeline: check clip, camera and audio bindings")
		return
	frame = -1
	_origin = 0
	_elapsed = 0.0
	playing = true
	advance_to(0)


func resume() -> void:
	if frame < 0 or frame >= duration - 1:
		restart()
		return
	if not is_bound():
		return
	_origin = frame
	_elapsed = 0.0
	playing = true
	if not mute_audio:
		for cue in cues(2):
			if cue <= frame:
				_play_offset(frame, cue)


func cues(track: int) -> PackedInt32Array:
	var all: PackedInt32Array
	var primary: int
	match track:
		1:
			all = cuts.duplicate()
			primary = cut_frame
		2:
			all = strikes.duplicate()
			primary = sound_frame
		3:
			all = markers.duplicate()
			primary = event_frame
		_:
			return PackedInt32Array()
	all.append(primary)
	all.sort()
	var result := PackedInt32Array()
	for cue in all:
		if cue >= 0 and cue < duration and (result.is_empty() or result[-1] != cue):
			result.append(cue)
	return result


func _play_offset(target: int, cue: int) -> void:
	var offset := float(target - cue) / fps
	if offset >= 0.0 and offset < audio.stream.get_length():
		audio.play(offset)


func _sample(target: int) -> void:
	frame = target
	motion.callback_mode_process = AnimationMixer.ANIMATION_CALLBACK_MODE_PROCESS_MANUAL
	if motion.assigned_animation != clip:
		motion.assigned_animation = clip
	motion.seek(float(frame) / fps, true, true)
	var camera := wide
	for cut in cues(1):
		if cut > frame:
			break
		camera = detail if camera == wide else wide
	if not camera.current:
		camera.make_current()


func advance_to(target: int) -> void:
	if not is_bound():
		pause()
		return
	if target <= frame:
		return
	var previous := frame
	_sample(mini(target, duration - 1))
	if not mute_audio:
		for cue in cues(2):
			if previous < cue and cue <= frame:
				_play_offset(frame, cue)
	if not mute_events:
		for cue in cues(3):
			if previous < cue and cue <= frame:
				marker_reached.emit(cue)


func _process(delta: float) -> void:
	if not playing:
		return
	_elapsed += delta
	var target := _origin + floori(_elapsed * fps + 0.0000001)
	if not is_bound():
		pause()
		return
	while loop and target >= duration:
		advance_to(duration - 1)
		audio.stop()
		frame = -1
		target -= duration
		_elapsed -= float(duration) / fps
	advance_to(target)
	if target >= duration:
		pause()
