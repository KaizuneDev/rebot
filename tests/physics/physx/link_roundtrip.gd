extends SceneTree
## The 2D world advances throughout a serialized 3D cable failure and repair.
var ball: RigidBody3D
var cable: PhysXLink3D
var marker := RigidBody2D.new()
var tick := 0
var breaks := 0

func _initialize() -> void:
	var rig := Node3D.new()
	for body in [StaticBody3D.new(), RigidBody3D.new()]:
		var moving := body is RigidBody3D
		body.name = "Ball" if moving else "Anchor"
		body.position.y = -0.8 if moving else 0.0
		rig.add_child(body)
		body.owner = rig
		var shape := CollisionShape3D.new()
		shape.shape = SphereShape3D.new()
		shape.shape.radius = 0.1
		body.add_child(shape)
		shape.owner = rig
	var joint := PhysXLink3D.new()
	joint.name = "Link"
	joint.body_a = ^"../Anchor"
	joint.body_b = ^"../Ball"
	joint.min_distance = 0.4
	joint.max_distance = 1.5
	joint.frame_a = Transform3D(Basis.IDENTITY, Vector3.DOWN * 0.25)
	joint.break_force = 2000
	rig.add_child(joint)
	joint.owner = rig
	var scene := PackedScene.new()
	if scene.pack(rig) != OK or ResourceSaver.save(scene, "user://link.tscn") != OK:
		quit(1)
		return
	rig.free()
	rig = ResourceLoader.load("user://link.tscn", "", ResourceLoader.CACHE_MODE_IGNORE).instantiate()
	root.add_child(rig)
	ball = rig.get_node("Ball")
	ball.can_sleep = false
	cable = rig.get_node("Link")
	cable.broken.connect(func(): breaks += 1)
	var circle := CollisionShape2D.new()
	circle.shape = CircleShape2D.new()
	marker.add_child(circle)
	root.add_child(marker)

func _physics_process(_delta: float) -> bool:
	tick += 1
	if tick in [80, 145, 190, 255, 290]:
		print("REBOT_SAMPLE ", tick, " ", ball.position.y, " breaks=", breaks, " marker=", marker.position.y)
	match tick:
		80:
			if abs(ball.position.y + 1.75) > 0.03 or breaks or marker.position.y < 100:
				quit(2)
			cable.max_distance = 1.0
		145:
			if abs(ball.position.y + 1.25) > 0.04:
				quit(3)
			cable.break_force = 1
		165:
			ball.mass = 2 # Rebuild topology. A broken link must stay broken.
		190:
			if breaks != 1 or not cable.is_broken() or ball.position.y > -2.5:
				quit(4)
			cable.fixed = true
			cable.break_force = 0
			cable.frame_a = Transform3D(Basis.IDENTITY, Vector3.DOWN)
			cable.repair()
			ball.position = Vector3.DOWN
			ball.linear_velocity = Vector3.ZERO
		255:
			if cable.is_broken() or abs(ball.position.y + 1.0) > 0.02 or breaks != 1:
				quit(5)
			cable.break_torque = 0.01
			ball.apply_torque_impulse(Vector3.RIGHT)
		290:
			if not cable.is_broken() or breaks != 2:
				quit(6)
			else:
				print("REBOT_LINK_OK breaks=2")
				quit()
	return false
