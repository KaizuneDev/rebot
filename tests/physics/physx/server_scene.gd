extends SceneTree
## Twice in one tree to exercise RID release, contact delivery and complete recreation.
var generation := 0
var tick := 0
var stage: Node3D
var bodies: Array[RigidBody3D] = []
var pin: PinJoint3D
var anchor: RigidBody3D
var shot: RigidBody3D
var reawakened := false
var began: int

func _initialize() -> void:
	began = Time.get_ticks_usec()
	_spawn()

func _attach(body: CollisionObject3D, geometry: Shape3D, x := 0.0) -> void:
	var collision := CollisionShape3D.new()
	collision.shape = geometry
	collision.position.x = x
	body.add_child(collision)

func _drop(shape: Shape3D, x: float) -> RigidBody3D:
	var body := RigidBody3D.new()
	body.position = Vector3(x, 3, 0)
	body.mass = 1.8
	body.physics_material_override = PhysicsMaterial.new()
	body.physics_material_override.friction = 0.6
	_attach(body, shape)
	stage.add_child(body)
	return body

func _spawn() -> void:
	tick = 0
	generation += 1
	reawakened = false
	stage = Node3D.new()
	root.add_child(stage)
	var floor_body := StaticBody3D.new()
	var mesh := BoxMesh.new()
	mesh.size = Vector3(26, 0.5, 8)
	_attach(floor_body, mesh.create_trimesh_shape())
	floor_body.position.y = -0.25
	stage.add_child(floor_body)
	bodies.clear()
	bodies.append(_drop(BoxShape3D.new(), -9))
	bodies.append(_drop(CapsuleShape3D.new(), -6))
	bodies.append(_drop(BoxMesh.new().create_convex_shape(), -3))
	var compound := _drop(SphereShape3D.new(), 0)
	_attach(compound, BoxShape3D.new(), 0.85)
	bodies.append(compound)
	shot = _drop(SphereShape3D.new(), 4)
	shot.continuous_cd = true
	shot.linear_velocity = Vector3(0, -250, 0)
	anchor = _drop(SphereShape3D.new(), 8)
	pin = PinJoint3D.new()
	pin.position = anchor.position
	stage.add_child(pin)
	pin.node_a = pin.get_path_to(anchor)

func _physics_process(_delta: float) -> bool:
	tick += 1
	if tick == 160:
		if absf(anchor.position.y - 3.0) > 0.15:
			push_error("Pin did not retain anchor: " + str(anchor.position))
		pin.queue_free()
		bodies[0].apply_central_impulse(Vector3.UP * 6)
	if tick == 161:
		# Removing a joint alone need not wake a sleeping actor on every server.
		anchor.sleeping = false
	if tick == 172:
		reawakened = bodies[0].position.y > 0.7
	if tick < 255:
		return false
	var heights := PackedFloat32Array()
	for body in bodies:
		heights.append(body.position.y)
		if not body.position.is_finite() or body.position.y < 0.2 or body.position.y > 1.25:
			push_error("Unexpected rest point: " + str(body.position))
	var query := PhysicsShapeQueryParameters3D.new()
	query.shape = SphereShape3D.new()
	query.transform.origin = bodies[1].position
	var hits := root.world_3d.direct_space_state.intersect_shape(query)
	if not shot.position.is_finite() or not anchor.position.is_finite() or hits.is_empty() or not reawakened or anchor.position.y > 1.0 or shot.position.y < 0.15:
		push_error("Overlap, wake, pin release or CCD failed")
	print("REBOT_MATRIX round=", generation, " tallies=", heights, " ccd=", shot.position.y, " wake=", reawakened, " overlaps=", hits.size(), " released=", anchor.position.y)
	stage.free()
	if generation == 1:
		_spawn()
		return false
	print("REBOT_MATRIX_DONE ticks=510 us=", Time.get_ticks_usec() - began)
	return true
