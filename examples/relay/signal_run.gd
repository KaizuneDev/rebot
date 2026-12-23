extends Node2D
## Collect the airborne signal. Geometry, motion and queries live in the 2D world.

const TARGETS := [Vector2(680, 312), Vector2(240, 296), Vector2(490, 328)]
const MINT := Color("5bf0c1")
const IRIS := Color("9781ff")

@onready var pilot: CharacterBody2D = $Pilot
var score := 0
var _tick := 0
var _testing := false
var _landed := false


func _ready() -> void:
	_testing = "--verify-2d" in OS.get_cmdline_user_args()


func _physics_process(delta: float) -> void:
	_tick += 1
	if Input.is_action_just_pressed("ui_cancel"):
		get_tree().change_scene_to_file("res://Relay.tscn")
		return
	var direction := Input.get_axis("ui_left", "ui_right")
	var jump := Input.is_action_just_pressed("ui_accept")
	if _testing:
		direction = 1.0
		jump = _tick == 45
	if pilot.is_on_floor():
		_landed = true
		if jump:
			pilot.velocity.y = -630.0
	pilot.velocity.x = direction * 330.0
	pilot.velocity.y += 1480.0 * delta
	pilot.move_and_slide()
	pilot.position.x = clampf(pilot.position.x, 24.0, 936.0)
	if pilot.position.distance_to(TARGETS[score % TARGETS.size()]) < 40.0:
		score += 1
		$HUD.text = "SIGNAL RUN     /     %02d" % score
	if _testing and _tick == 60:
		var query := PhysicsRayQueryParameters2D.create(Vector2(840, 100), Vector2(840, 510))
		var hit := get_world_2d().direct_space_state.intersect_ray(query)
		if hit.get("collider") != $Floor or not _landed or pilot.position.y > 340 or pilot.position.x < 400:
			push_error("Native 2D motion or floor query failed")
			get_tree().quit(1)
		else:
			print("REBOT_2D_OK floor=contact ray=hit jump=airborne")
			get_tree().quit()
	queue_redraw()


func _draw() -> void:
	draw_rect(Rect2(0, 0, 960, 540), Color("101628"))
	for i in 25:
		draw_line(Vector2(i * 40, 100), Vector2(i * 40, 440), Color("1b2340"))
	for j in 9:
		draw_line(Vector2(0, 100 + j * 40), Vector2(960, 100 + j * 40), Color("1b2340"))
	draw_rect(Rect2(0, 440, 960, 100), Color("202945"))
	draw_line(Vector2(0, 440), Vector2(960, 440), MINT, 3)
	var signal_position: Vector2 = TARGETS[score % TARGETS.size()]
	draw_circle(signal_position, 10, Color("ffe3ad"))
	draw_arc(signal_position, 22 + sin(_tick / 9.0) * 4, 0, TAU, 64, IRIS, 3, true)
	draw_circle(pilot.position, 20, MINT)
	draw_circle(pilot.position + Vector2(6, -4), 6, Color("101628"))
