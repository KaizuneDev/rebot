extends SceneTree
## Gear and rack-and-pinion couplings: serialized, reloaded, driven by a hinge
## motor, measured against the SDK constraint, then loaded from a legacy file.
const AXIS_Z := Transform3D(Basis(Vector3.UP, -PI / 2), Vector3.ZERO) # Local X -> world Z.
const RATIO := 2.0
const RACK_RATIO := TAU * 20 / (2.0 * 10) # 20 rack teeth over 2 units, 10 pinion teeth.
var ticks := 0
var stage := "gear"
var rig: Node3D
var coupling: PhysXLink3D

func body(parent: Node, name: String, at: Vector3, moving: bool) -> PhysicsBody3D:
	var node: PhysicsBody3D = RigidBody3D.new() if moving else StaticBody3D.new()
	node.name = name
	node.position = at
	if moving:
		node.gravity_scale = 0
		node.can_sleep = false
	parent.add_child(node)
	node.owner = parent
	var collider := CollisionShape3D.new()
	collider.shape = SphereShape3D.new()
	collider.shape.radius = 0.3
	node.add_child(collider)
	collider.owner = parent
	return node

func hinge(parent: Node, name: String, target: String, at: Vector3, speed: float) -> HingeJoint3D:
	var joint := HingeJoint3D.new()
	joint.name = name
	joint.position = at
	joint.node_a = NodePath("../Base")
	joint.node_b = NodePath("../" + target)
	if speed != 0:
		joint.set_flag(HingeJoint3D.FLAG_ENABLE_MOTOR, true)
		joint.set_param(HingeJoint3D.PARAM_MOTOR_TARGET_VELOCITY, speed)
		joint.set_param(HingeJoint3D.PARAM_MOTOR_MAX_IMPULSE, 100)
	parent.add_child(joint)
	joint.owner = parent
	return joint

func build_gear() -> Node3D:
	var scene := Node3D.new()
	body(scene, "Base", Vector3.ZERO, false)
	body(scene, "GearA", Vector3.LEFT, true)
	body(scene, "GearB", Vector3.RIGHT, true)
	hinge(scene, "HingeA", "GearA", Vector3.LEFT, 4.0)
	hinge(scene, "HingeB", "GearB", Vector3.RIGHT, 0.0)
	var link := PhysXLink3D.new()
	link.name = "Gear"
	link.mode = PhysXLink3D.MODE_GEAR
	link.body_a = ^"../GearA"
	link.body_b = ^"../GearB"
	link.joint_a = ^"../HingeA"
	link.joint_b = ^"../HingeB"
	link.ratio = RATIO
	link.frame_a = AXIS_Z
	link.frame_b = AXIS_Z
	scene.add_child(link)
	link.owner = scene
	return scene

func build_rack() -> Node3D:
	var scene := Node3D.new()
	body(scene, "Base", Vector3.ZERO, false)
	body(scene, "Pinion", Vector3.UP, true)
	body(scene, "Rack", Vector3.DOWN * 0.2, true)
	hinge(scene, "Pivot", "Pinion", Vector3.UP, TAU)
	var slider := SliderJoint3D.new()
	slider.name = "Rail"
	slider.position = Vector3.DOWN * 0.2
	slider.node_a = ^"../Base"
	slider.node_b = ^"../Rack"
	slider.set_param(SliderJoint3D.PARAM_LINEAR_LIMIT_LOWER, -5)
	slider.set_param(SliderJoint3D.PARAM_LINEAR_LIMIT_UPPER, 5)
	scene.add_child(slider)
	slider.owner = scene
	var link := PhysXLink3D.new()
	link.name = "Mesh"
	link.mode = PhysXLink3D.MODE_RACK_AND_PINION
	link.body_a = ^"../Pinion"
	link.body_b = ^"../Rack"
	link.joint_a = ^"../Pivot"
	link.joint_b = ^"../Rail"
	link.ratio = RACK_RATIO
	link.frame_a = AXIS_Z
	link.frame_b = Transform3D.IDENTITY
	scene.add_child(link)
	link.owner = scene
	return scene

func reload(scene: Node3D, path: String) -> Node3D:
	var packed := PackedScene.new()
	if packed.pack(scene) != OK or ResourceSaver.save(packed, path) != OK:
		push_error("Failed to persist coupling fixture")
		quit(1)
		return null
	scene.free()
	var copy: Node3D = ResourceLoader.load(path, "PackedScene", ResourceLoader.CACHE_MODE_IGNORE).instantiate()
	root.add_child(copy)
	return copy

func _initialize() -> void:
	rig = reload(build_gear(), "user://gear.tscn")
	coupling = rig.get_node("Gear")
	if coupling.mode != PhysXLink3D.MODE_GEAR or coupling.ratio != RATIO or coupling.joint_b != ^"../HingeB" or coupling.fixed:
		push_error("Gear coupling did not survive serialization")
		quit(2)

func _physics_process(_delta: float) -> bool:
	ticks += 1
	if stage == "gear" and ticks == 90:
		var a: float = rig.get_node("GearA").angular_velocity.z
		var b: float = rig.get_node("GearB").angular_velocity.z
		print("REBOT_GEAR omega_a=", a, " omega_b=", b, " ratio=", RATIO)
		# The SDK row is ratio * omega_a + omega_b = 0: aligned axes counter-rotate like meshing teeth.
		if absf(absf(a) - 4.0) > 0.2 or absf(b + RATIO * a) > 0.05 * absf(a):
			push_error("Gear coupling did not hold the ratio")
			return true
		rig.queue_free()
		rig = reload(build_rack(), "user://rack.tscn")
		stage = "rack"
		ticks = 0
	elif stage == "rack" and ticks == 60:
		var omega: float = rig.get_node("Pinion").angular_velocity.z
		var speed: Vector3 = rig.get_node("Rack").linear_velocity
		print("REBOT_RACK omega=", omega, " rack=", speed, " ratio=", RACK_RATIO)
		# omega + v * ratio * sign = 0, so the rack travels |omega| / ratio per second.
		if absf(absf(omega) - TAU) > 0.3 or absf(absf(speed.x) - absf(omega) / RACK_RATIO) > 0.05 or absf(speed.y) > 0.01:
			push_error("Rack and pinion coupling did not hold the ratio")
			return true
		rig.queue_free()
		stage = "legacy"
	elif stage == "legacy":
		var legacy := FileAccess.open("user://legacy_link.tscn", FileAccess.WRITE)
		legacy.store_string('[gd_scene format=3]\n\n[node name="Rig" type="Node3D"]\n\n[node name="Link" type="PhysXLink3D" parent="."]\nbody_a = NodePath("../A")\nbody_b = NodePath("../B")\nfixed = true\nbreak_torque = 0.5\n')
		legacy.close()
		var old: Node3D = ResourceLoader.load("user://legacy_link.tscn", "PackedScene", ResourceLoader.CACHE_MODE_IGNORE).instantiate()
		var link: PhysXLink3D = old.get_node("Link")
		var ok := link.mode == PhysXLink3D.MODE_FIXED and link.fixed and link.break_torque == 0.5
		link.fixed = false
		ok = ok and link.mode == PhysXLink3D.MODE_DISTANCE
		var packed := PackedScene.new()
		link.mode = PhysXLink3D.MODE_FIXED
		ok = ok and packed.pack(old) == OK and ResourceSaver.save(packed, "user://legacy_saved.tscn") == OK
		var saved := FileAccess.get_file_as_string("user://legacy_saved.tscn")
		ok = ok and "mode = 1" in saved and "fixed = " not in saved
		old.free()
		if not ok:
			push_error("Legacy `fixed` scenes must load as MODE_FIXED and save as `mode`")
			return true
		print("REBOT_COUPLING_OK")
		return true
	return false
