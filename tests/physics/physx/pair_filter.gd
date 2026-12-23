extends SceneTree
## The two dynamic bodies share a compound floor. Filtering one pair must
## neither disable the other body nor affect area monitoring.
var tick := 0
var floor_body := StaticBody3D.new()
var probe := RigidBody3D.new()
var other := RigidBody3D.new()
var trigger := Area3D.new()
var entries := 0
var exits := 0

func box(parent: PhysicsBody3D, x: float, size: Vector3, disabled := false) -> void:
	var collider := CollisionShape3D.new()
	var geometry := BoxShape3D.new()
	geometry.size = size
	collider.position.x = x
	collider.shape = geometry
	collider.disabled = disabled
	parent.add_child(collider)

func _initialize() -> void:
	box(floor_body, -2, Vector3(3, 0.4, 3))
	box(floor_body, 2, Vector3(3, 0.4, 3))
	root.add_child(floor_body)
	var monitor := CollisionShape3D.new()
	monitor.shape = BoxShape3D.new()
	trigger.position = Vector3(-2, 1.5, 0)
	trigger.collision_mask = 2
	trigger.collision_layer = 0
	trigger.add_child(monitor)
	trigger.body_entered.connect(func(body):
		if body == probe:
			entries += 1)
	trigger.body_exited.connect(func(body):
		if body == probe:
			exits += 1)
	root.add_child(trigger)
	for actor in [probe, other]:
		box(actor, 0, Vector3.ONE)
		actor.position = Vector3(-2 if actor == probe else 2, 3, 0)
		actor.collision_layer = 2
		actor.collision_mask = 1
		root.add_child(actor)
	floor_body.add_collision_exception_with(probe)

func _physics_process(_delta: float) -> bool:
	tick += 1
	if tick == 75:
		if probe.position.y > -1.0 or absf(other.position.y - 0.7) > 0.1 or entries != 1 or exits != 1:
			push_error("Pair or area isolation failed: %s, %s, %d, %d" % [probe.position, other.position, entries, exits])
		floor_body.remove_collision_exception_with(probe)
		probe.position = Vector3(-2, 3, 0)
		probe.linear_velocity = Vector3.ZERO
	if tick == 155:
		if absf(probe.position.y - 0.7) > 0.1:
			push_error("Re-enabled contact missing")
		floor_body.get_child(0).disabled = true
		probe.sleeping = false
	if tick < 240:
		return false
	if not probe.position.is_finite() or probe.position.y > -1.0 or absf(other.position.y - 0.7) > 0.1:
		push_error("Disabled child still supporting probe or other child lost")
	print("REBOT_FILTER ticks=", tick, " trigger=", entries, "/", exits, " control=", other.position.y)
	return true
