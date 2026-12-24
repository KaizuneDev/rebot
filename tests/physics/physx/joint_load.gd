extends SceneTree
## Break limits on the standard joints. A two kilogram body hangs from each joint,
## which must carry the weight, fail once when overloaded and hold again after repair().
const MASS := 2.0
const LIMIT := 60.0
const OVERLOAD := 100.0
var ticks := 0
var weight := 0.0
var rigs: Array[Dictionary] = []


func add_rig(joint: Joint3D, at: Vector3) -> void:
	var anchor := StaticBody3D.new()
	anchor.position = at
	root.add_child(anchor)
	var load_body := RigidBody3D.new()
	load_body.position = at
	load_body.mass = MASS
	load_body.can_sleep = false
	load_body.linear_damp_mode = RigidBody3D.DAMP_MODE_REPLACE
	var collider := CollisionShape3D.new()
	collider.shape = SphereShape3D.new()
	load_body.add_child(collider)
	root.add_child(load_body)
	joint.position = at
	joint.break_force = LIMIT
	root.add_child(joint)
	joint.node_a = joint.get_path_to(anchor)
	joint.node_b = joint.get_path_to(load_body)
	var rig := {"joint": joint, "body": load_body, "start": at.y, "events": 0}
	joint.broken.connect(func() -> void: rig.events += 1)
	rigs.append(rig)


func fail(rig: Dictionary, reason: String) -> bool:
	push_error("%s: %s (y=%s force=%s events=%d)" % [rig.joint.get_class(), reason, rig.body.position.y, rig.joint.get_applied_force(), rig.events])
	return true


func _initialize() -> void:
	weight = MASS * float(ProjectSettings.get_setting("physics/3d/default_gravity"))
	var joints: Array[Joint3D] = [PinJoint3D.new(), HingeJoint3D.new(), SliderJoint3D.new(), ConeTwistJoint3D.new(), Generic6DOFJoint3D.new()]
	for index in joints.size():
		add_rig(joints[index], Vector3(index * 5.0, 0, 0))


func _physics_process(_delta: float) -> bool:
	ticks += 1
	for rig in rigs:
		if ticks == 60:
			var force: float = rig.joint.get_applied_force()
			print("REBOT_LOAD ", rig.joint.get_class(), " force=", snappedf(force, 0.01), " weight=", snappedf(weight, 0.01))
			if rig.joint.is_broken() or absf(rig.body.position.y - rig.start) > 0.05:
				return fail(rig, "did not hold a load below its limit")
			if absf(force - weight) > 0.1 * weight:
				return fail(rig, "reported a load that is not the hanging weight")
		if ticks > 60 and ticks <= 70:
			rig.body.apply_central_force(Vector3.DOWN * OVERLOAD)
		if ticks == 100:
			if not rig.joint.is_broken() or rig.events != 1 or rig.body.position.y > rig.start - 0.5:
				return fail(rig, "did not break exactly once under overload")
			if rig.joint.get_applied_force() != 0.0:
				return fail(rig, "still reports a load while broken")
			rig.body.linear_velocity = Vector3.ZERO
			rig.body.angular_velocity = Vector3.ZERO
			rig.body.global_transform = Transform3D(Basis.IDENTITY, rig.joint.position)
			rig.joint.repair()
		if ticks == 160 and (rig.joint.is_broken() or rig.events != 1 or absf(rig.body.position.y - rig.start) > 0.1):
			return fail(rig, "did not hold after repair")
	if ticks == 160:
		print("REBOT_LOAD_OK joints=", rigs.size())
		return true
	return false
