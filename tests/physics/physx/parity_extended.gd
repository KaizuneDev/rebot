extends SceneTree
## Serialize the joint graph, then exercise it in a fresh instance. No live RIDs are saved.
var stage: Node3D
var tick := 0
var probe: RigidBody3D
var platform: StaticBody3D
var control: RigidBody3D

func attach(parent: Node, label: String, child: Node) -> void:
	child.name = label
	parent.add_child(child)
	child.owner = stage

func body(label: String, x: float, fixed := false) -> PhysicsBody3D:
	var obj: PhysicsBody3D = StaticBody3D.new() if fixed else RigidBody3D.new()
	obj.position = Vector3(x, 0 if fixed else 3, 0)
	attach(stage, label, obj)
	var shape := CollisionShape3D.new()
	var box := BoxShape3D.new()
	if fixed:
		box.size = Vector3(7, 0.4, 4)
	shape.shape = box
	attach(obj, "Box", shape)
	return obj

func _initialize() -> void:
	stage = Node3D.new()
	stage.name = "Fixture"
	var hinge := HingeJoint3D.new()
	hinge.set_flag(HingeJoint3D.FLAG_USE_LIMIT, true)
	hinge.set_param(HingeJoint3D.PARAM_LIMIT_LOWER, -0.5)
	hinge.set_param(HingeJoint3D.PARAM_LIMIT_UPPER, 0.5)
	var slide := SliderJoint3D.new()
	slide.set_param(SliderJoint3D.PARAM_LINEAR_LIMIT_LOWER, -1.0)
	slide.set_param(SliderJoint3D.PARAM_LINEAR_LIMIT_UPPER, 1.0)
	var cone := ConeTwistJoint3D.new()
	cone.set_param(ConeTwistJoint3D.PARAM_SWING_SPAN, 0.5)
	cone.set_param(ConeTwistJoint3D.PARAM_TWIST_SPAN, 0.5)
	var free_x := Generic6DOFJoint3D.new()
	free_x.set_flag_x(Generic6DOFJoint3D.FLAG_ENABLE_LINEAR_LIMIT, false)
	var joints := [PinJoint3D.new(), hinge, slide, cone, Generic6DOFJoint3D.new(), free_x]
	for i in joints.size():
		var actor := body("Actor%d" % i, 5.0 * i)
		var joint: Joint3D = joints[i]
		joint.position = actor.position
		joint.node_a = NodePath("../Actor%d" % i)
		attach(stage, "Joint%d" % i, joint)
	body("Floor", 35, true)
	body("Control", 37)
	var test := body("Probe", 33) as RigidBody3D
	test.center_of_mass_mode = RigidBody3D.CENTER_OF_MASS_MODE_CUSTOM
	test.center_of_mass = Vector3(0.1, 0, 0)
	test.mass = 2.0
	test.inertia = Vector3(2, 3, 4)
	var packed := PackedScene.new()
	if packed.pack(stage) != OK or ResourceSaver.save(packed, "res://fixture.tscn") != OK:
		push_error("Serialization failed")
		quit(1)
		return
	stage.free()
	stage = ResourceLoader.load("res://fixture.tscn", "PackedScene", ResourceLoader.CACHE_MODE_IGNORE).instantiate()
	root.add_child(stage)
	probe = stage.get_node("Probe")
	platform = stage.get_node("Floor")
	control = stage.get_node("Control")
	probe.add_collision_exception_with(platform)
	stage.get_node("Actor2").linear_velocity = Vector3.RIGHT * 5
	stage.get_node("Actor5").linear_velocity = Vector3.RIGHT

func _physics_process(_delta: float) -> bool:
	tick += 1
	if tick == 65:
		if probe.position.y > -1 or absf(control.position.y - 0.7) > 0.15:
			push_error("Pair isolation failed: %s %s" % [probe.position, control.position])
		if absf(probe.center_of_mass.x - 0.1) > 0.001 or probe.inertia != Vector3(2, 3, 4):
			push_error("Lost serialized mass properties")
		probe.remove_collision_exception_with(platform)
		probe.mass = 3
		probe.inertia = Vector3(4, 5, 6)
		probe.position = Vector3(33, 3, 0)
		probe.linear_velocity = Vector3.ZERO
		stage.get_node("Joint1").set_param(HingeJoint3D.PARAM_LIMIT_UPPER, 0.3)
	if tick == 100:
		var spring := stage.get_node("Joint5") as Generic6DOFJoint3D
		spring.set_param_x(Generic6DOFJoint3D.PARAM_LINEAR_SPRING_STIFFNESS, 90.0)
		spring.set_param_x(Generic6DOFJoint3D.PARAM_LINEAR_SPRING_DAMPING, 18.0)
		spring.set_flag_x(Generic6DOFJoint3D.FLAG_ENABLE_LINEAR_SPRING, true)
		if stage.get_node("Actor5").position.x < 25.5:
			push_error("D6 did not move along free axis")
	if tick < 185:
		return false
	for i in 6:
		var pos: Vector3 = stage.get_node("Actor%d" % i).position
		if not pos.is_finite() or absf(pos.y - 3) > 0.12 or (i == 2 and absf(pos.x - 10) > 1.1) or (i == 5 and absf(pos.x - 25.0) > 0.05):
			push_error("Joint %d out of bounds: %s" % [i, pos])
	if not probe.position.is_finite() or absf(probe.position.y - 0.7) > 0.17:
		push_error("Contact not restored: " + str(probe.position))
	print("REBOT_EXTENDED ticks=", tick, " probe=", probe.position, " free=", stage.get_node("Actor5").position)
	return true
