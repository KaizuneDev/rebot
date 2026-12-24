extends SceneTree
## Disposable project only. The original scene stays byte-identical during migration.

func store(node: Node, path: String) -> bool:
	var scene := PackedScene.new()
	return scene.pack(node) == OK and ResourceSaver.save(scene, path) == OK

func check() -> bool:
	var old := Node3D.new()
	old.name = "Original"
	if not store(old, "res://legacy.tscn"):
		return false
	old.free()
	var before := FileAccess.get_sha256("res://legacy.tscn")
	var actor := GameObject3D.new()
	actor.name = "Hero"
	actor.tag = &"Pilot"
	actor.object_layer = 64
	var prefab := load("res://legacy.tscn") as PackedScene
	var instance := prefab.instantiate()
	if not actor.add_component(instance, true) or actor.add_component(instance, true):
		return false
	var lens := Camera3D.new()
	lens.name = "Lens"
	lens.fov = 54
	lens.process_mode = Node.PROCESS_MODE_ALWAYS
	if not actor.add_component(lens, true):
		return false
	actor.set_component_enabled(lens, false)
	var nested := GameObject3D.new()
	nested.name = "Nested"
	actor.add_child(nested)
	nested.owner = actor
	if actor.add_component(nested) or actor.get_components().size() != 2:
		return false
	var transient := AudioStreamPlayer3D.new()
	if not actor.add_component(transient) or not actor.detach_component(transient):
		return false
	transient.free()
	for cycle in 5:
		if not store(actor, "res://actor.tscn"):
			return false
		actor.free()
		var result := ResourceLoader.load("res://actor.tscn", "", ResourceLoader.CACHE_MODE_IGNORE) as PackedScene
		actor = result.instantiate() as GameObject3D
		if not actor or actor.get_child_count() != 3 or actor.tag != &"Pilot" or actor.object_layer != 64:
			return false
		lens = actor.get_component(&"Camera3D") as Camera3D
		if not lens or lens.fov != 54 or lens.visible or actor.is_component_enabled(lens):
			return false
		if actor.get_node("Original").scene_file_path != "res://legacy.tscn":
			return false
	actor.set_component_enabled(lens, true)
	if lens.process_mode != Node.PROCESS_MODE_ALWAYS or not lens.visible:
		return false
	var copy := actor.duplicate() as GameObject3D
	if not copy or copy.get_component(&"Camera3D") == lens:
		return false
	copy.free()
	actor.free()
	var begin := Time.get_ticks_usec()
	var world := GameObject3D.new()
	for index in 2048:
		var entity := GameObject3D.new()
		world.add_child(entity)
		entity.add_component(Node.new())
		if entity.get_components().size() != 1:
			return false
	var build_us := Time.get_ticks_usec() - begin
	var ref: WeakRef = weakref(world.get_child(1024))
	world.free()
	if ref.get_ref() != null or before != FileAccess.get_sha256("res://legacy.tscn"):
		return false
	print("REBOT_OBJECT_OK cycles=5 instances=2048 build_us=", build_us)
	return true

func _initialize() -> void:
	quit(0 if check() else 1)
