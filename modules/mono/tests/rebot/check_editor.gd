@tool
extends EditorPlugin


func _enter_tree() -> void:
	call_deferred("_run")


func _run() -> void:
	while EditorInterface.get_resource_filesystem().is_scanning():
		await get_tree().process_frame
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
