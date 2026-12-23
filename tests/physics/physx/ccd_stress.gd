extends SceneTree
## Count failures per launch, not the number of frames spent below the plate.
const COUNT := 32
const PERIOD := 45
const VOLLEYS := 4
var shots: Array[RigidBody3D] = []
var missed := {}
var touched := {}
var invalid := 0
var tick := 0
var began: int
var baseline: int
var peak: int

func shape_on(body: PhysicsBody3D, geometry: Shape3D, offset := 0.0) -> void:
	var collider := CollisionShape3D.new()
	collider.shape = geometry
	collider.position.x = offset
	body.add_child(collider)

func _initialize() -> void:
	var plate := StaticBody3D.new()
	var geometry := BoxShape3D.new()
	geometry.size = Vector3(120, 0.05, 120)
	shape_on(plate, geometry)
	root.add_child(plate)
	for i in COUNT:
		var ball := RigidBody3D.new()
		ball.continuous_cd = true
		ball.can_sleep = false
		ball.max_contacts_reported = 8
		ball.contact_monitor = true
		var sphere := SphereShape3D.new()
		sphere.radius = 0.2
		shape_on(ball, sphere)
		if i % 2:
			shape_on(ball, sphere, 0.42)
		shots.append(ball)
		root.add_child(ball)
	launch()
	baseline = OS.get_static_memory_usage()
	began = Time.get_ticks_usec()

func launch() -> void:
	for i in COUNT:
		var ball := shots[i]
		ball.transform = Transform3D(Basis.IDENTITY, Vector3((i % 8) * 2 - 7, 3.15, floori(i / 8.0) * 2 - 3))
		ball.linear_velocity = Vector3.DOWN * 180
		ball.angular_velocity = Vector3.RIGHT * (20 if i % 3 else 0)

func _physics_process(_dt: float) -> bool:
	if tick > 0:
		for i in COUNT:
			var ball := shots[i]
			var id := floori((tick - 1) / float(PERIOD)) * COUNT + i
			if not ball.transform.is_finite() or not ball.linear_velocity.is_finite():
				invalid += 1
			if ball.position.y < -0.2:
				missed[id] = true
			if ball.get_contact_count() > 0:
				touched[id] = true
		peak = maxi(peak, OS.get_static_memory_usage())
		if tick == PERIOD * VOLLEYS:
			print("REBOT_CCD ", JSON.stringify({"hz": Engine.physics_ticks_per_second, "shots": COUNT * VOLLEYS,
				"tunneled": missed.size(), "contacted": touched.size(), "invalid": invalid,
				"elapsed_us": Time.get_ticks_usec() - began, "peak_bytes": peak, "baseline_bytes": baseline}))
			return true
		if tick % PERIOD == 0:
			launch()
	tick += 1
	return false
