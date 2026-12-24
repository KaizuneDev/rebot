@tool
extends EditorPlugin


func _enter_tree() -> void:
	call_deferred("_run")


func _run() -> void:
	while EditorInterface.get_resource_filesystem().is_scanning():
		await get_tree().process_frame
	if ClassDB.class_exists("GameObject3D"):
		var create := get_tree().root.find_child("CreateGameObject", true, false) as Button
		if not create:
			push_error("Missing GameObject root action")
			get_tree().quit(1)
			return
		create.pressed.emit()
		for i in 8:
			await get_tree().process_frame
		var root := EditorInterface.get_edited_scene_root()
		var add := EditorInterface.get_inspector().find_child("AddComponent", true, false) as MenuButton
		if not root or not root.is_class("GameObject3D") or not add:
			push_error("Missing GameObject or component inspector")
			get_tree().quit(1)
			return
		add.get_popup().id_pressed.emit(1)
		var history := get_undo_redo().get_history_undo_redo(get_undo_redo().get_object_history_id(root))
		if root.get_child_count() != 1 or not root.get_child(0) is MeshInstance3D or root.get_child(0).owner != root:
			push_error("Inspector failed to attach component")
			get_tree().quit(1)
			return
		if not history.undo() or root.get_child_count() or not history.redo() or root.get_child_count() != 1:
			push_error("Inspector component undo/redo failed")
			get_tree().quit(1)
			return
		print("REBOT: GameObject inspector add/undo/redo passed")
	var settings := EditorInterface.get_editor_settings()
	var cases := [
		[false, "", "GDScript"],
		[true, "", "C#"],
		[true, "GDScript", "GDScript"],
		[false, "C#", "C#"],
		[true, "missing", "C#"],
	]
	for scenario in cases:
		ProjectSettings.set_setting("dotnet/project/prefer_csharp", scenario[0])
		settings.set_project_metadata("script_setup", "last_selected_language", scenario[1])
		var dialog := ScriptCreateDialog.new()
		add_child(dialog)
		dialog.config("Node", "res://Example")
		var chosen = settings.get_project_metadata("script_setup", "last_selected_language")
		dialog.free()
		if chosen != scenario[2]:
			push_error("Script choice %s returned %s" % [scenario, chosen])
			get_tree().quit(1)
			return
	print("REBOT: language checks passed")

	var menu := get_tree().root.find_child("CSharpTools", true, false) as PopupMenu
	if not menu:
		push_error("C# editor menu missing")
		get_tree().quit(1)
		return
	menu.id_pressed.emit(menu.get_item_id(0))
	get_tree().quit()
