@tool
extends EditorPlugin
## Installed only in the disposable project created by verify_relay.py.


func _enter_tree() -> void:
	call_deferred("_check")


func _check() -> void:
	while EditorInterface.get_resource_filesystem().is_scanning():
		await get_tree().process_frame
	EditorInterface.open_scene_from_path("res://Relay.tscn")
	for i in 10:
		await get_tree().process_frame
	var root := EditorInterface.get_edited_scene_root()
	if not root:
		push_error("Relay scene was not opened")
		return
	var panel := get_tree().root.find_child("RebotTimeline", true, false) as EditorDock
	if not panel:
		push_error("Timeline dock not registered")
		return
	var graph := get_tree().root.find_child("RebotRenderGraph", true, false) as EditorDock
	assert(graph)
	var physics := get_tree().root.find_child("RebotPhysics", true, false) as EditorDock
	if not physics or not physics.find_children("*", "ItemList", true, false).size():
		push_error("Physics debugger not registered")
		return
	# Solver controls exist and stay disabled until a debug session streams a frame.
	var hold := physics.find_child("Hold", true, false) as Button
	var step := physics.find_child("Step", true, false) as Button
	var speed := physics.find_child("Speed", true, false) as SpinBox
	if not hold or not step or not speed or not hold.disabled or not step.disabled or speed.editable or speed.value != 1.0:
		push_error("Physics solver controls missing or enabled without a session")
		return
	print("REBOT_PHYSICS_DOCK_OK controls=3")
	if OS.has_environment("REBOT_TEST_GRAPH"):
		graph.make_visible()
		var picker: EditorFileDialog = graph.get("picker")
		var open: Button
		for button in graph.find_children("*", "Button", true, false):
			if button.text == "Open graph":
				open = button
		assert(open)
		open.pressed.emit()
		assert(picker.visible)
		picker.hide()
		assert(graph.call("load_graph", OS.get_environment("REBOT_TEST_GRAPH")))
		var rows: Dictionary = graph.get("rows")
		var items: Dictionary = graph.get("items")
		assert(items.size() == rows.size())
		var transitions := 0
		var followed := false
		for id in rows:
			items[id].select(0)
			var changes: ItemList = graph.get("changes")
			assert(changes.item_count == rows[id].textures.size())
			transitions += changes.item_count
			if not followed and not rows[id].next.is_empty():
				graph.call("_follow", 0, graph.get("children_list"))
				assert(graph.get("focus_id") == int(rows[id].next[0]))
				followed = true
		assert(followed and transitions > 0)
		graph.call("_filter", "absent-kind-xyz")
		assert(items.is_empty())
		assert(not graph.call("load_graph", "res://project.godot"))
		graph.call("_filter", "")
		assert(items.size() == rows.size())
		print("REBOT_GRAPH_OK commands=", rows.size(), " transitions=", transitions)
	var assets := get_tree().root.find_child("RebotAssets", true, false) as EditorDock
	assert(assets)
	assets.make_visible()
	for i in 15:
		await get_tree().process_frame
	var search := assets.find_child("SearchResources", true, false) as LineEdit
	assert(search)
	search.text = "Relay.tscn"
	assets.call("refresh")
	assert(assets.get("matched") == ["res://Relay.tscn"])
	var catalog: Tree = assets.get("list")
	catalog.get_root().get_first_child().select(0)
	await get_tree().process_frame
	assert(assets.get("details").text.contains("Chime.wav"))
	assets.get("star").button_pressed = true
	assert(assets.get("favorites").has("res://Relay.tscn"))
	search.text = "Chime.wav"
	assets.call("refresh")
	catalog.get_root().get_first_child().select(0)
	await get_tree().process_frame
	var references: ItemList = assets.get("references")
	var linked := false
	for index in references.item_count:
		if references.get_item_metadata(index) == "res://Relay.tscn":
			references.item_activated.emit(index)
			linked = true
			break
	assert(linked and assets.get("selected") == "res://Relay.tscn")
	print("REBOT_ASSETS_OK inventory=1 dependencies=Chime.wav favorite=true reverse=Relay.tscn")
	panel.make_visible()
	EditorInterface.edit_node(root)
	for i in 5:
		await get_tree().process_frame
	var inspector := EditorInterface.get_inspector()
	assert(inspector.get_edited_object() == root)
	var field: EditorProperty
	for item in inspector.find_children("*", "EditorProperty", true, false):
		if item.get_edited_property() == &"Pulse":
			field = item
			break
	if not field:
		push_error("Managed Pulse field absent from Inspector")
		return
	assert(is_equal_approx(root.get("Pulse"), 2.0))
	field.emit_changed(&"Pulse", 3.5)
	await get_tree().process_frame
	assert(is_equal_approx(root.get("Pulse"), 3.5))
	var manager := get_undo_redo()
	var history := manager.get_history_undo_redo(manager.get_object_history_id(root))
	assert(history.undo())
	assert(is_equal_approx(root.get("Pulse"), 2.0))
	assert(history.redo())
	assert(is_equal_approx(root.get("Pulse"), 3.5))
	var seq := root.get_node("Sequence")
	var next_button: Button
	for button in panel.find_children("*", "Button", true, false):
		if button.text == "Next":
			next_button = button
	assert(next_button and not next_button.disabled)
	seq.seek_frame(47)
	next_button.pressed.emit()
	assert(seq.frame == 48)
	var output_picker := panel.find_child("RenderDestination", true, false) as EditorFileDialog
	var render: Button
	for button in panel.find_children("*", "Button", true, false):
		if button.text == "Render PNG":
			render = button
	assert(render and not render.disabled)
	render.pressed.emit()
	assert(not output_picker.visible) # Inspector changed Pulse: do not render stale disk state.
	var extra_button: Button
	for button in panel.find_children("*", "Button", true, false):
		if button.text == "Event +":
			extra_button = button
	assert(extra_button)
	extra_button.pressed.emit()
	assert(seq.markers == PackedInt32Array([48]))
	assert(history.undo() and seq.markers.is_empty())
	assert(history.redo() and seq.markers == PackedInt32Array([48]))
	seq.locked = 4
	seq.seek_frame(25)
	extra_button.pressed.emit()
	assert(seq.markers == PackedInt32Array([48]))
	seq.seek_frame(48)
	# No 3D thumbnail can be rendered by the headless dummy driver.
	EditorInterface.save_scene_as("res://Relay.tscn", false)
	var saved := ResourceLoader.load("res://Relay.tscn", "PackedScene", ResourceLoader.CACHE_MODE_IGNORE) as PackedScene
	var copy := saved.instantiate()
	assert(is_equal_approx(copy.get("Pulse"), 3.5))
	assert(copy.get_node("Sequence").markers == PackedInt32Array([48]))
	copy.free()
	await get_tree().process_frame
	render.pressed.emit()
	assert(output_picker.visible)
	output_picker.hide()
	if OS.get_environment("REBOT_TEST_RENDER_UI") == "1":
		var destination := ProjectSettings.globalize_path("res://.godot")
		output_picker.dir_selected.emit(destination)
		var deadline := Time.get_ticks_msec() + 90000
		while Time.get_ticks_msec() < deadline:
			await get_tree().create_timer(0.25).timeout
			var found := false
			for directory in DirAccess.get_directories_at(destination):
				if not directory.begins_with("Rebot-Shots-"):
					continue
				var folder := destination.path_join(directory)
				if FileAccess.file_exists(folder.path_join("complete.json")):
					assert(DirAccess.get_files_at(folder.path_join("000-cuts")).size() == 96)
					found = true
			if found:
				break
		assert(Time.get_ticks_msec() < deadline)
		print("REBOT_UI_RENDER_OK frames=96")
	print("REBOT_CUES_OK edit=1 lock=1 undo=1 redo=1 reload=1")
	print("REBOT_EDITOR_OK inspector=Pulse undo=1 redo=1 saved=3.5 timeline=48")
	get_tree().quit()
