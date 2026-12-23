@tool
extends EditorPlugin

const ROWS := ["Motion", "Cut", "Sound", "Event"]
const KEYS := [&"", &"cut_frame", &"sound_frame", &"event_frame"]
const COLORS := [Color("8a7eff"), Color("4bdab0"), Color("66b7ff"), Color("ffb86d")]
const LEFT := 92.0
const ROW := 26.0

var output_picker: EditorFileDialog
var render_status: Label
var render_button: Button
var render_pid := -1
var render_folder := ""
var graph: EditorDock
var assets: EditorDock
var dock: EditorDock
var board: Control
var status: Label
var buttons: Array[Button] = []
var sequence: Node
var drag_row := -1
var drag_target := -1
var extra_keys := [&"", &"cuts", &"strikes", &"markers"]
var zoom := 1.0


func _enter_tree() -> void:
	dock = EditorDock.new()
	dock.name = "RebotTimeline"
	dock.title = "Rebot Timeline"
	dock.default_slot = EditorDock.DOCK_SLOT_BOTTOM
	var layout := VBoxContainer.new()
	dock.add_child(layout)
	var controls := HFlowContainer.new()
	layout.add_child(controls)
	for action in ["Restart", "Play", "Pause", "Previous", "Next", "Cut +", "Sound +", "Event +", "Zoom +", "Zoom -"]:
		var button := Button.new()
		button.text = action
		button.pressed.connect(_control.bind(action))
		controls.add_child(button)
		buttons.append(button)
	render_button = Button.new()
	render_button.text = "Render PNG"
	render_button.tooltip_text = "Save first. Render the entire camera track in a new folder using a separate process."
	render_button.pressed.connect(_choose_destination)
	controls.add_child(render_button)
	output_picker = EditorFileDialog.new()
	output_picker.name = "RenderDestination"
	output_picker.access = EditorFileDialog.ACCESS_FILESYSTEM
	output_picker.file_mode = EditorFileDialog.FILE_MODE_OPEN_DIR
	output_picker.title = "Choose parent directory for new image sequence"
	output_picker.dir_selected.connect(_render_saved)
	dock.add_child(output_picker)
	render_status = Label.new()
	render_status.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	render_status.hide()
	layout.add_child(render_status)
	status = Label.new()
	controls.add_child(status)
	board = Control.new()
	board.custom_minimum_size = Vector2(360, ROW * 5 + 4)
	board.draw.connect(_draw_tracks)
	board.gui_input.connect(_track_input)
	board.tooltip_text = "Drag to scrub or move a primary cue. Add cues at the playhead. Right-click an additional cue to remove it."
	var scroll := ScrollContainer.new()
	scroll.vertical_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	board.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	scroll.add_child(board)
	layout.add_child(scroll)
	add_dock(dock)
	assets = preload("res://addons/rebot_timeline/asset_browser.gd").new()
	assets.name = "RebotAssets"
	assets.title = "Rebot Assets"
	assets.default_slot = EditorDock.DOCK_SLOT_BOTTOM
	add_dock(assets)
	graph = preload("res://addons/rebot_timeline/render_graph.gd").new()
	graph.name = "RebotRenderGraph"
	graph.title = "Render Graph"
	graph.default_slot = EditorDock.DOCK_SLOT_BOTTOM
	add_dock(graph)
	var palette := EditorInterface.get_command_palette()
	palette.add_command("Rebot/Render Graph", "rebot/graph", graph.make_visible)
	palette.add_command("Rebot/Show Assets", "rebot/assets", assets.make_visible)
	palette.add_command("Rebot/Show Timeline", "rebot/timeline", dock.make_visible)
	scene_changed.connect(_bind_scene)
	_bind_scene(EditorInterface.get_edited_scene_root())


func _exit_tree() -> void:
	if is_instance_valid(sequence):
		sequence.pause()
	var palette := EditorInterface.get_command_palette()
	palette.remove_command("rebot/graph")
	remove_dock(graph)
	graph.queue_free()
	palette.remove_command("rebot/assets")
	palette.remove_command("rebot/timeline")
	remove_dock(assets)
	assets.queue_free()
	remove_dock(dock)
	dock.queue_free()


func _bind_scene(root: Node) -> void:
	if is_instance_valid(sequence):
		sequence.pause()
	sequence = root.get_node_or_null("Sequence") if root else null
	if sequence and sequence.get_script() != preload("res://addons/rebot_timeline/sequence.gd"):
		sequence = null
	drag_row = -1
	_update_display()


func _choose_destination() -> void:
	render_status.show()
	var root := EditorInterface.get_edited_scene_root()
	if not root or root.scene_file_path.is_empty() or EditorInterface.get_unsaved_scenes().has(root.scene_file_path):
		render_status.text = "Save the scene before rendering."
		return
	render_status.text = "Rendering uses the saved scene and project resolution."
	output_picker.set_meta("scene", root.scene_file_path)
	output_picker.popup_centered_ratio(0.7)


func _render_saved(parent: String) -> void:
	var root := EditorInterface.get_edited_scene_root()
	if render_pid > 0 or not root or not is_instance_valid(sequence) or not sequence.is_bound():
		return
	if root.scene_file_path != output_picker.get_meta("scene", "") or EditorInterface.get_unsaved_scenes().has(root.scene_file_path):
		render_status.text = "Scene changed. Save it and start again."
		return
	render_folder = parent.path_join("Rebot-Shots-%d-%d" % [int(Time.get_unix_time_from_system()), Time.get_ticks_usec()])
	var args := PackedStringArray(["--path", ProjectSettings.globalize_path("res://"), "--audio-driver", "Dummy",
			root.scene_file_path, "--", "--render-dir=" + render_folder])
	render_pid = OS.create_process(OS.get_executable_path(), args)
	render_status.text = "Rendering: " + render_folder if render_pid > 0 else "Unable to launch the render process."


func _process(_delta: float) -> void:
	if render_pid > 0 and not OS.is_process_running(render_pid):
		var complete := FileAccess.file_exists(render_folder.path_join("complete.json"))
		render_status.text = ("Completed: " if complete else "Incomplete render: ") + render_folder
		render_pid = -1
	if is_instance_valid(dock) and dock.is_visible_in_tree():
		_update_display()


func _update_display() -> void:
	var bound: bool = is_instance_valid(sequence) and sequence.is_bound()
	render_button.disabled = not bound or render_pid > 0
	for button in buttons:
		button.disabled = not bound
	if not bound:
		status.text = "Select a scene with a bound Sequence"
	else:
		status.text = "   %03d / %03d   ·   %d fps" % [maxi(0, sequence.frame), sequence.duration - 1, sequence.fps]
	board.queue_redraw()


func _control(action: String) -> void:
	if not is_instance_valid(sequence):
		return
	match action:
		"Restart": sequence.restart()
		"Play": sequence.resume()
		"Pause": sequence.pause()
		"Previous": sequence.seek_frame(sequence.frame - 1)
		"Next": sequence.seek_frame(sequence.frame + 1)
		"Cut +": _edit_extra(1, sequence.frame, true)
		"Sound +": _edit_extra(2, sequence.frame, true)
		"Event +": _edit_extra(3, sequence.frame, true)
		"Zoom +", "Zoom -":
			zoom = clampf(zoom * (2.0 if action == "Zoom +" else 0.5), 1.0, 32.0)
			board.custom_minimum_size.x = 360.0 * zoom * EditorInterface.get_editor_scale()


func _edit_extra(row: int, target: int, adding: bool) -> void:
	if target < 0 or sequence.locked & (1 << (row - 1)):
		return
	var key: StringName = extra_keys[row]
	var old: PackedInt32Array = sequence.get(key)
	var updated := old.duplicate()
	if adding:
		if sequence.cues(row).has(target):
			return
		updated.append(target)
		updated.sort()
	else:
		var index := updated.find(target)
		if index < 0:
			return
		updated.remove_at(index)
	var history := get_undo_redo()
	history.create_action("Edit Rebot cues", UndoRedo.MERGE_DISABLE, sequence)
	history.add_do_property(sequence, key, updated)
	history.add_undo_property(sequence, key, old)
	history.commit_action()
	sequence.seek_frame(maxi(0, sequence.frame))


func _pixel(index: int) -> float:
	return LEFT + (board.size.x - LEFT - 12.0) * index / float(sequence.duration - 1)


func _draw_tracks() -> void:
	if not is_instance_valid(sequence) or not sequence.is_bound():
		return
	var font := board.get_theme_default_font()
	var right := board.size.x - 12.0
	var tick := maxi(1, ceili(sequence.duration * 52.0 / (right - LEFT)))
	for frame in range(0, sequence.duration, tick):
		var x := _pixel(frame)
		board.draw_string(font, Vector2(x, 17), str(frame), HORIZONTAL_ALIGNMENT_LEFT, -1, 12)
		board.draw_line(Vector2(x, 21), Vector2(x, 130), Color(1, 1, 1, 0.15))
	for i in ROWS.size():
		var top := ROW * (i + 1)
		var value: int = 0 if i == 0 else sequence.get(KEYS[i])
		if drag_row == i and i > 0:
			value = drag_target
		var label: String = ROWS[i] if i == 0 else "%s  %d" % [ROWS[i], value]
		board.draw_string(font, Vector2(4, top + 16), label, HORIZONTAL_ALIGNMENT_LEFT, -1, 13, COLORS[i])
		board.draw_rect(Rect2(LEFT, top, right - LEFT, 21), Color(COLORS[i], 0.14))
		var x := _pixel(clampi(value, 0, sequence.duration - 1))
		var length := right - x if i < 2 else 4.0
		if i == 2:
			length = minf(right - x, _pixel(roundi(sequence.audio.stream.get_length() * sequence.fps)) - LEFT)
		board.draw_rect(Rect2(x, top, maxf(4, length), 21), Color(COLORS[i], 0.68))
		if i > 0:
			for cue in sequence.get(extra_keys[i]):
				if cue >= 0 and cue < sequence.duration:
					board.draw_rect(Rect2(_pixel(cue) - 2, top, 5, 21), COLORS[i])
	var head := _pixel(maxi(0, sequence.frame))
	board.draw_line(Vector2(head, 20), Vector2(head, 130), Color.WHITE, 2)


func _track_input(event: InputEvent) -> void:
	if not is_instance_valid(sequence) or not sequence.is_bound():
		return
	if event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_RIGHT and event.pressed:
		var row := floori(event.position.y / ROW) - 1
		if row > 0 and row < 4:
			for cue in sequence.get(extra_keys[row]):
				if absf(_pixel(cue) - event.position.x) <= 5:
					_edit_extra(row, cue, false)
					break
		return
	if event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT:
		if event.pressed:
			drag_row = clampi(floori(event.position.y / ROW) - 1, 0, 3)
			if drag_row > 0 and sequence.locked & (1 << (drag_row - 1)):
				drag_row = -1
				return
			sequence.pause()
		elif drag_row >= 0:
			if drag_row > 0 and drag_target >= 0:
				_move_cue(KEYS[drag_row], drag_target)
			drag_row = -1
			drag_target = -1
	if drag_row >= 0 and event is InputEventMouse:
		var fraction: float = (event.position.x - LEFT) / (board.size.x - LEFT - 12.0)
		drag_target = roundi(clampf(fraction, 0.0, 1.0) * (sequence.duration - 1))
		if drag_row == 0:
			sequence.seek_frame(drag_target)
		else:
			drag_target = clampi(snappedi(drag_target, maxi(1, sequence.snap_frames)), 0, sequence.duration - 1)


func _move_cue(key: StringName, value: int) -> void:
	var old: int = sequence.get(key)
	if old == value:
		return
	var history := get_undo_redo()
	history.create_action("Move Rebot cue", UndoRedo.MERGE_DISABLE, sequence)
	history.add_do_property(sequence, key, value)
	history.add_undo_property(sequence, key, old)
	history.commit_action()
