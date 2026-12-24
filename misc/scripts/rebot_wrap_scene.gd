extends SceneTree
## Run with --path PROJECT --script SCRIPT -- res://old.tscn NewFolder
## Work offline on trusted projects. Never update project settings or existing assets.

func _initialize() -> void:
	var args := OS.get_cmdline_user_args()
	if args.size() != 2 or not args[0].begins_with("res://") or args[0].simplify_path() != args[0] or not args[1].is_valid_identifier():
		printerr("Expected res://source.tscn and a new top-level folder identifier")
		quit(1)
		return
	var folder := "res://" + args[1]
	var source := ResourceLoader.load(args[0], "PackedScene") as PackedScene
	if not source or not source.can_instantiate():
		quit(2)
		return
	var original := source.instantiate()
	if not original is Node3D or original is GameObject3D:
		if original:
			original.free()
		printerr("Only legacy 3D roots can be wrapped")
		quit(3)
		return
	var wrapper := GameObject3D.new()
	wrapper.name = args[1]
	var scene := PackedScene.new()
	if not wrapper.add_component(original, true) or scene.pack(wrapper) != OK:
		wrapper.free()
		quit(4)
		return
	wrapper.free()
	# Exclusive directory creation avoids overwriting a file, folder or symlink.
	if DirAccess.make_dir_absolute(folder) != OK:
		printerr("REBOT_WRAP_REFUSED: destination must be new and writable")
		quit(5)
		return
	var path := folder.path_join("wrapper.tscn")
	if ResourceSaver.save(scene, path) != OK:
		quit(6)
		return
	var saved := ResourceLoader.load(path, "PackedScene", ResourceLoader.CACHE_MODE_IGNORE) as PackedScene
	var restored := saved.instantiate() if saved else null
	var matched := restored is GameObject3D and restored.get_child_count() == 1 and restored.get_child(0).scene_file_path == args[0]
	if restored:
		restored.free()
	if matched:
		print("REBOT_WRAP_OK ", path)
	quit(0 if matched else 7)
