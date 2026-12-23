extends SceneTree
## Backend-neutral fixture. Runs once per process so the 3D manager is selected at startup.
var ticks := 0
var floor_body := StaticBody3D.new()
var ball := RigidBody3D.new()
var gate := Area3D.new()
var actor := CharacterBody3D.new()
var entered := 0
var exited := 0
var contacts := 0
var minimum := INF
var start_us := 0
var owner_id := RID()

func _shape(body: CollisionObject3D, geometry: Shape3D, at: Vector3) -> void:
	var shape := CollisionShape3D.new()
	shape.shape = geometry
	body.add_child(shape)
	body.position = at
	root.add_child(body)

func _initialize() -> void:
	var slab := BoxShape3D.new()
	slab.size = Vector3(24, 1, 24)
	floor_body.collision_layer = 2
	_shape(floor_body, slab, Vector3(0, -0.5, 0))
	var volume := BoxShape3D.new()
	volume.size = Vector3(2, 0.6, 2)
	gate.collision_layer = 0
	gate.collision_mask = 1
	gate.body_entered.connect(_entered)
	gate.body_exited.connect(_exited)
	_shape(gate, volume, Vector3(0, 2.2, 0))
	var sphere := SphereShape3D.new()
	sphere.radius = 0.4
	ball.continuous_cd = true
	ball.contact_monitor = true
	ball.max_contacts_reported = 4
	ball.collision_mask = 2
	ball.body_entered.connect(_contact)
	_shape(ball, sphere, Vector3(0, 4, 0))
	owner_id = ball.get_rid()
	actor.collision_mask = 2
	actor.collision_layer = 4
	_shape(actor, sphere, Vector3(3, 1, 0))
	start_us = Time.get_ticks_usec()

func _entered(body: Node3D) -> void:
	if body == ball:
		entered += 1

func _exited(body: Node3D) -> void:
	if body == ball:
		exited += 1

func _contact(body: Node3D) -> void:
	if body == floor_body:
		contacts += 1

func _physics_process(_delta: float) -> bool:
	ticks += 1
	if ticks > 1:
		actor.velocity = Vector3(0.4, -1.5, 0)
		actor.move_and_slide()
	minimum = minf(minimum, ball.position.y)
	if ticks < 180:
		return false
	var space := root.world_3d.direct_space_state
	var ray := PhysicsRayQueryParameters3D.create(Vector3(2, 4, 0), Vector3(2, -2, 0), 2)
	var hit := space.intersect_ray(ray)
	ray.collision_mask = 8
	var miss := space.intersect_ray(ray)
	var query := PhysicsShapeQueryParameters3D.new()
	query.shape = SphereShape3D.new()
	query.transform.origin = Vector3(-3, 3, 0)
	query.motion = Vector3(0, -6, 0)
	query.collision_mask = 2
	var fraction := space.cast_motion(query)
	var restored := PhysicsServer3D.body_get_state(owner_id, PhysicsServer3D.BODY_STATE_TRANSFORM) as Transform3D
	var result := {
		"backend": ProjectSettings.get_setting("physics/3d/physics_engine"),
		"ticks": ticks, "elapsed_us": Time.get_ticks_usec() - start_us,
		"ray": hit.get("collider") == floor_body, "mask": miss.is_empty(),
		"motion_fraction": fraction[0] if fraction.size() == 2 else -1.0,
		"entered": entered, "exited": exited, "contacts": contacts,
		"rest_y": ball.position.y, "lowest_y": minimum, "sleep": ball.sleeping,
		"floor": actor.is_on_floor(), "moved": actor.position.x > 3.5,
		"server_sync": restored.origin.distance_to(ball.global_position) < 0.01,
	}
	print("REBOT_PARITY ", JSON.stringify(result))
	return true
