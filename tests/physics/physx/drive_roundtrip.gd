extends SceneTree
## Connect two actual bodies, serialize the drive settings, reverse both
## velocities in flight, then replace the motor with a torsion spring.
var ticks := 0
var actor: RigidBody3D
var link: Generic6DOFJoint3D
var first: Vector2
var second: Vector2

func append_shape(parent: PhysicsBody3D) -> void:
	var collider := CollisionShape3D.new()
	collider.shape = BoxShape3D.new()
	parent.add_child(collider)
	collider.owner = parent.get_parent()

func _initialize() -> void:
	var scene := Node3D.new()
	var anchor := StaticBody3D.new()
	anchor.name = "Anchor"
	scene.add_child(anchor)
	anchor.owner = scene
	append_shape(anchor)
	actor = RigidBody3D.new()
	actor.name = "Carriage"
	actor.gravity_scale = 0
	actor.can_sleep = false
	scene.add_child(actor)
	actor.owner = scene
	append_shape(actor)
	link = Generic6DOFJoint3D.new()
	link.name = "Drive"
	link.node_a = NodePath("../Anchor")
	link.node_b = NodePath("../Carriage")
	link.exclude_nodes_from_collision = true
	link.set_flag_x(Generic6DOFJoint3D.FLAG_ENABLE_LINEAR_LIMIT, false)
	link.set_flag_x(Generic6DOFJoint3D.FLAG_ENABLE_ANGULAR_LIMIT, false)
	link.set_param_x(Generic6DOFJoint3D.PARAM_LINEAR_DRIVE_FORCE_LIMIT, 80)
	link.set_param_x(Generic6DOFJoint3D.PARAM_ANGULAR_DRIVE_TORQUE_LIMIT, 30)
	link.set_param_x(Generic6DOFJoint3D.PARAM_LINEAR_MOTOR_TARGET_VELOCITY, 0.4)
	link.set_param_x(Generic6DOFJoint3D.PARAM_ANGULAR_MOTOR_TARGET_VELOCITY, 0.6)
	link.set_flag_x(Generic6DOFJoint3D.FLAG_ENABLE_LINEAR_MOTOR, true)
	link.set_flag_x(Generic6DOFJoint3D.FLAG_ENABLE_ANGULAR_MOTOR, true)
	scene.add_child(link)
	link.owner = scene
	var packed := PackedScene.new()
	if packed.pack(scene) != OK or ResourceSaver.save(packed, "res://drive.tscn") != OK:
		push_error("Failed to persist D6 fixture")
		quit(1)
		return
	scene.free()
	scene = ResourceLoader.load("res://drive.tscn", "PackedScene", ResourceLoader.CACHE_MODE_IGNORE).instantiate()
	root.add_child(scene)
	actor = scene.get_node("Carriage")
	link = scene.get_node("Drive")

func _physics_process(_delta: float) -> bool:
	ticks += 1
	if ticks == 70:
		first = Vector2(actor.position.x, actor.rotation.x)
		link.set_param_x(Generic6DOFJoint3D.PARAM_LINEAR_MOTOR_TARGET_VELOCITY, -0.4)
		link.set_param_x(Generic6DOFJoint3D.PARAM_ANGULAR_MOTOR_TARGET_VELOCITY, -0.6)
	if ticks == 102:
		second = Vector2(actor.position.x, actor.rotation.x)
		link.set_flag_x(Generic6DOFJoint3D.FLAG_ENABLE_ANGULAR_MOTOR, false)
		link.set_flag_x(Generic6DOFJoint3D.FLAG_ENABLE_LINEAR_MOTOR, false)
		link.set_param_x(Generic6DOFJoint3D.PARAM_ANGULAR_SPRING_STIFFNESS, 14)
		link.set_param_x(Generic6DOFJoint3D.PARAM_ANGULAR_SPRING_DAMPING, 3)
		link.set_flag_x(Generic6DOFJoint3D.FLAG_ENABLE_ANGULAR_SPRING, true)
	if ticks < 195:
		return false
	print("REBOT_DRIVE first=", first, " second=", second, " spring=", actor.rotation.x)
	if not actor.transform.is_finite() or first.x < 0.32 or first.y < 0.5 or first.x - second.x < 0.12 or first.y - second.y < 0.18 or absf(actor.rotation.x) > 0.03:
		push_error("Drive, direction reversal or torsion spring failed")
	return true
