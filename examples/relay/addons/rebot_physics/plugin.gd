@tool
extends EditorPlugin
## Remote sessions send data, not scene objects. Selection resolves local nodes only.
class Receiver extends EditorDebuggerPlugin:
	signal sampled(frame: Dictionary, session_id: int)
	signal ended(session_id: int)

	func _has_capture(prefix: String) -> bool:
		return prefix == "rebot_physx"

	func _setup_session(id: int) -> void:
		get_session(id).stopped.connect(func(): ended.emit(id))

	func _capture(message: String, data: Array, id: int) -> bool:
		if message != "rebot_physx:frame" or data.size() != 1 or not data[0] is Dictionary:
			return false
		sampled.emit(data[0], id)
		return true

var receiver: Receiver
var dock: EditorDock
var summary: Label
var search: LineEdit
var rows: ItemList
var overlay: CheckBox
var hold: Button
var single: Button
var speed: SpinBox
var frame: Dictionary
var session := -1

func _enter_tree() -> void:
	dock = EditorDock.new()
	dock.name = "RebotPhysics"
	dock.title = "Rebot Physics"
	dock.default_slot = EditorDock.DOCK_SLOT_BOTTOM
	var panel := VBoxContainer.new()
	dock.add_child(panel)
	summary = Label.new()
	summary.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	panel.add_child(summary)
	var controls := HBoxContainer.new()
	panel.add_child(controls)
	search = LineEdit.new()
	search.placeholder_text = "Filter by scene path / state / layer"
	search.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	search.text_changed.connect(func(_text): _refresh())
	controls.add_child(search)
	overlay = CheckBox.new()
	overlay.text = "3D overlay"
	overlay.toggled.connect(func(_enabled): update_overlays())
	controls.add_child(overlay)
	# Solver controls travel over the debugger channel to the running game's PhysXSimulation.
	hold = Button.new()
	hold.name = "Hold"
	hold.toggle_mode = true
	hold.text = "Pause solver"
	hold.toggled.connect(func(pressed: bool): _control("pause" if pressed else "resume", 0))
	controls.add_child(hold)
	single = Button.new()
	single.name = "Step"
	single.text = "Step 1"
	single.pressed.connect(func(): _control("step", 1))
	controls.add_child(single)
	speed = SpinBox.new()
	speed.name = "Speed"
	speed.min_value = 0.05
	speed.max_value = 4.0
	speed.step = 0.05
	speed.value = 1.0
	speed.prefix = "speed"
	speed.value_changed.connect(func(value: float): _control("speed", value))
	controls.add_child(speed)
	rows = ItemList.new()
	rows.size_flags_vertical = Control.SIZE_EXPAND_FILL
	rows.item_activated.connect(_select)
	panel.add_child(rows)
	add_dock(dock)
	receiver = Receiver.new()
	receiver.sampled.connect(_sample)
	receiver.ended.connect(_stop)
	add_debugger_plugin(receiver)
	set_force_draw_over_forwarding_enabled()
	_stop(-1)

func _exit_tree() -> void:
	remove_debugger_plugin(receiver)
	remove_dock(dock)
	dock.queue_free()

func _stop(id: int) -> void:
	if id == session:
		session = -1
		frame = {}
		summary.text = "Waiting for PhysX CPU • Run with remote debugging and debug/physx/stream_frames enabled."
		_refresh()
		update_overlays()
	_enable_controls(session >= 0)

func _enable_controls(enabled: bool) -> void:
	hold.disabled = not enabled
	single.disabled = not enabled
	speed.editable = enabled

func _control(command: String, value: float) -> void:
	if session < 0:
		return
	receiver.get_session(session).send_message("rebot_physx:control", [command, value])

func _sample(data: Dictionary, id: int) -> void:
	if not data.has_all(["space", "bodies", "contacts", "anchors", "awake", "sleeping", "pairs", "solve_us", "adds", "removes", "constraint_bytes", "joints", "active_constraints"]):
		return
	var fresh := session != id
	session = id
	frame = data
	var clock := " • tick %d • step %.4f s • speed %.2f%s" % [data.get("tick", 0), data.get("delta", 0.0), data.get("speed", 1.0), " • HELD" if data.get("paused", false) else ""]
	summary.text = ("CPU • session %d / space %d • solve %d µs • %d awake / %d asleep • %d joints • %d active constraints • %d contact pairs • %d sampled points • broadphase +%d / −%d • contact constraints %d B" % [id, data.space, data.solve_us, data.awake, data.sleeping, data.joints, data.active_constraints, data.pairs, data.contacts.size(), data.adds, data.removes, data.constraint_bytes]) + clock
	if fresh:
		_enable_controls(true)
	_refresh()
	if overlay.button_pressed:
		update_overlays()

func _refresh() -> void:
	rows.clear()
	for body in frame.get("bodies", []):
		var line := "%s    %s   layer %d    COM %s    v %s    ω %s" % [body[0], "Sleeping" if body[4] else "Awake", body[5], body[1], body[2], body[3]]
		if search.text.is_empty() or line.containsn(search.text):
			rows.set_item_metadata(rows.add_item(line), body[0])

func _select(index: int) -> void:
	var root := EditorInterface.get_edited_scene_root()
	var path := String(rows.get_item_metadata(index))
	if not root or not path.begins_with("/root/") or ".." in path:
		return
	var parts := path.trim_prefix("/root/").split("/", true, 1)
	if parts[0] != root.name:
		return
	var node := root if parts.size() == 1 else root.get_node_or_null(NodePath(parts[1]))
	if node is PhysicsBody3D:
		EditorInterface.get_selection().clear()
		EditorInterface.get_selection().add_node(node)
		EditorInterface.edit_node(node)

func _forward_3d_force_draw_over_viewport(canvas: Control) -> void:
	if not overlay.button_pressed or frame.is_empty():
		return
	var camera := EditorInterface.get_editor_viewport_3d(0).get_camera_3d()
	if not camera:
		return
	var lines := []
	for body in frame.bodies:
		var center: Vector3 = body[1]
		if not camera.is_position_behind(center):
			canvas.draw_circle(camera.unproject_position(center), 4, Color.GRAY if body[4] else Color.AQUAMARINE)
		lines.append([center, center + body[2] * 0.12, Color.CYAN])
		lines.append([center, center + body[3] * 0.12, Color.ORANGE])
	for contact in frame.contacts:
		lines.append([contact[0], contact[0] + contact[1] * 0.3, Color.RED])
	for pair in frame.anchors:
		lines.append([pair[0].origin, pair[1].origin, Color.YELLOW])
		for anchor in pair:
			for axis in 3:
				lines.append([anchor.origin, anchor.origin + anchor.basis[axis] * 0.25, [Color.RED, Color.GREEN, Color.BLUE][axis]])
	for line in lines:
		if not camera.is_position_behind(line[0]) and not camera.is_position_behind(line[1]):
			canvas.draw_line(camera.unproject_position(line[0]), camera.unproject_position(line[1]), line[2], 2)
