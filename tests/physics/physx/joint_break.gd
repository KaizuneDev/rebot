extends SceneTree
## Inherited joints break on the PhysX server: a pin under a 98 N load with a
## 50 N limit, a hinge under a torque impulse, then a repaired pin holds again.
var anchor: StaticBody3D
var ball: RigidBody3D
var pin: PinJoint3D
var wheel: RigidBody3D
var hinge: HingeJoint3D
var ticks := 0
var pin_broke_at := 0
var hinge_broke_at := 0
var control: PinJoint3D

func body(name: String, at: Vector3, mass: float) -> RigidBody3D:
	var node := RigidBody3D.new()
	node.name = name
	node.position = at
	node.mass = mass
	node.can_sleep = false
	var collider := CollisionShape3D.new()
	collider.shape = SphereShape3D.new()
	collider.shape.radius = 0.2
	node.add_child(collider)
	root.add_child(node)
	return node

func _initialize() -> void:
	anchor = StaticBody3D.new()
	anchor.name = "Anchor"
	var collider := CollisionShape3D.new()
	collider.shape = BoxShape3D.new()
	anchor.add_child(collider)
	root.add_child(anchor)
	ball = body("Ball", Vector3(0, -1, 0), 10)
	pin = PinJoint3D.new()
	pin.node_a = ^"../Anchor"
	pin.node_b = ^"../Ball"
	pin.break_force = 50 # Gravity pulls 98 N.
	pin.broken.connect(func(): pin_broke_at = ticks)
	root.add_child(pin)
	wheel = body("Wheel", Vector3(3, 0, 0), 1)
	wheel.gravity_scale = 0
	hinge = HingeJoint3D.new()
	hinge.position = Vector3(3, 0, 0)
	hinge.node_a = ^"../Anchor"
	hinge.node_b = ^"../Wheel"
	hinge.break_torque = 0.5
	hinge.broken.connect(func(): hinge_broke_at = ticks)
	root.add_child(hinge)
	var keeper := body("Keeper", Vector3(-3, -1, 0), 10)
	control = PinJoint3D.new()
	control.position = Vector3(-3, 0, 0)
	control.node_a = ^"../Anchor"
	control.node_b = ^"../Keeper"
	root.add_child(control) # Unlimited: must never break.

func fail(reason: String) -> bool:
	push_error(reason)
	return true

func _physics_process(_delta: float) -> bool:
	ticks += 1
	match ticks:
		30:
			if pin_broke_at == 0 or not pin.is_broken() or ball.position.y > -1.2 or ball.linear_velocity.y > -0.5:
				return fail("The loaded pin must break and release the ball")
			if hinge_broke_at != 0 or control.is_broken():
				return fail("Unloaded joints must stay intact")
			wheel.apply_torque_impulse(Vector3(4, 0, 0)) # Off-axis for a Z hinge.
		60:
			if hinge_broke_at == 0 or not hinge.is_broken():
				return fail("The hinge must break under an off-axis torque impulse")
			pin.repair()
			pin.break_force = 0
			ball.position = Vector3(0, -1, 0)
			ball.linear_velocity = Vector3.ZERO
		120:
			print("REBOT_BREAK pin=", pin_broke_at, " hinge=", hinge_broke_at, " repaired_y=", ball.position.y, " keeper_y=", control.get_node(control.node_b).position.y)
			if pin.is_broken() or absf(ball.position.y + 1.0) > 0.05 or control.is_broken() or absf(control.get_node(control.node_b).position.y + 1.0) > 0.05:
				return fail("A repaired pin and the unlimited pin must hold their bodies")
			print("REBOT_BREAK_OK")
			return true
	return false
