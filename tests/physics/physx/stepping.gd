extends SceneTree
## Hold, single-step, slow down and release the PhysX solver from a script
## while the scene tree keeps ticking at the project rate.
var ball: RigidBody3D
var ticks := 0
var held_tick := 0
var held_y := 0.0
var stepped_y := 0.0
var released_velocity := 0.0

func _initialize() -> void:
	ball = RigidBody3D.new()
	ball.position = Vector3(0, 5, 0)
	ball.can_sleep = false
	ball.linear_damp_mode = RigidBody3D.DAMP_MODE_REPLACE # No default damping: dv must equal g * speed * dt per tick.
	ball.linear_damp = 0
	var collider := CollisionShape3D.new()
	collider.shape = SphereShape3D.new()
	ball.add_child(collider)
	root.add_child(ball)

func fail(reason: String) -> bool:
	push_error(reason)
	return true

func _physics_process(_delta: float) -> bool:
	ticks += 1
	match ticks:
		10:
			if PhysXSimulation.is_paused() or PhysXSimulation.get_speed() != 1.0 or PhysXSimulation.get_tick() < 9:
				return fail("Unexpected initial controls")
			held_tick = PhysXSimulation.get_tick()
			held_y = ball.position.y
			PhysXSimulation.set_paused(true)
		40:
			if ball.position.y != held_y or PhysXSimulation.get_tick() != held_tick or ball.linear_velocity.y == 0:
				return fail("A held solver must keep pose, velocity and tick")
			PhysXSimulation.step(1)
		41:
			if PhysXSimulation.get_tick() != held_tick + 1 or ball.position.y >= held_y:
				return fail("One queued step must advance exactly one tick")
			stepped_y = ball.position.y
		70:
			if ball.position.y != stepped_y or PhysXSimulation.get_tick() != held_tick + 1:
				return fail("The solver must hold again after the queued step")
			PhysXSimulation.set_speed(0.5)
			PhysXSimulation.set_paused(false)
			released_velocity = ball.linear_velocity.y
		130:
			var gained := ball.linear_velocity.y - released_velocity
			var expected := -9.8 * 0.5
			print("REBOT_STEPPING tick=", PhysXSimulation.get_tick(), " last_step=", PhysXSimulation.get_last_step(), " dv=", gained)
			if absf(gained - expected) > 0.01 * absf(expected) or absf(PhysXSimulation.get_last_step() - 1.0 / 120) > 0.0001 or PhysXSimulation.get_tick() != held_tick + 61:
				return fail("Half speed must integrate half the gravity per tick")
			PhysXSimulation.reset_controls()
			if PhysXSimulation.is_paused() or PhysXSimulation.get_speed() != 1.0:
				return fail("reset_controls must restore live simulation")
			print("REBOT_STEPPING_OK")
			return true
	return false
