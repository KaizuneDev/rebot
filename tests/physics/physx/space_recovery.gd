extends SceneTree
var tick := 0
var box := RigidBody3D.new()
var ground := CollisionShape3D.new()

func _initialize() -> void:
	var floor_body := StaticBody3D.new()
	ground.shape = WorldBoundaryShape3D.new()
	floor_body.add_child(ground)
	root.add_child(floor_body)
	var collider := CollisionShape3D.new()
	collider.shape = BoxShape3D.new()
	box.position.y = 2
	box.add_child(collider)
	root.add_child(box)

func _physics_process(_dt: float) -> bool:
	tick += 1
	if tick == 90:
		if absf(box.position.y - 0.5) > 0.08:
			push_error("Unsupported plane did not use a functioning compatibility space")
		var plate := BoxShape3D.new()
		plate.size = Vector3(10, 1, 10)
		ground.position.y = -0.5
		ground.shape = plate
		box.position.y = 2
		box.sleeping = false
	if tick < 185:
		return false
	if not box.position.is_finite() or absf(box.position.y - 0.5) > 0.08:
		push_error("Failed to restore solver")
	print("REBOT_RECOVERED y=", box.position.y)
	return true
