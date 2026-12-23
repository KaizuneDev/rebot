extends CanvasLayer
## F3: opt-in viewport GPU/CPU timestamps. Unreported counters are not estimates.

@onready var report := Label.new()
var frames := 0
var samples: Array[float] = []
var measuring := false
var diagnostic := false
var before := 0

func _ready() -> void:
	layer = 100
	var panel := PanelContainer.new()
	panel.position = Vector2(16, 16)
	panel.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var surface := StyleBoxFlat.new()
	surface.bg_color = Color("131b2bef")
	surface.set_content_margin_all(14)
	surface.set_corner_radius_all(8)
	panel.add_theme_stylebox_override("panel", surface)
	report.add_theme_font_size_override("font_size", 14)
	report.add_theme_color_override("font_color", Color("d4f5ff"))
	panel.add_child(report)
	add_child(panel)
	diagnostic = "--profile-relay" in OS.get_cmdline_user_args()
	_toggle(diagnostic)

func _unhandled_key_input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and not event.echo and event.keycode == KEY_F3:
		_toggle(not measuring)

func _toggle(enable: bool) -> void:
	visible = enable
	measuring = enable
	set_process(enable)
	frames = 0
	before = Time.get_ticks_usec()
	samples.clear()
	if DisplayServer.get_name() != "headless":
		RenderingServer.viewport_set_measure_render_time(get_viewport().get_viewport_rid(), enable)

func _exit_tree() -> void:
	if measuring and is_instance_valid(get_viewport()):
		_toggle(false)

func _ms(value: float) -> String:
	return "%.2f ms" % value if value > 0.0 else "n/a"

func _process(_delta: float) -> void:
	var now := Time.get_ticks_usec()
	frames += 1
	if frames > 10:
		samples.append((now - before) / 1000.0)
		if samples.size() > 120:
			samples.pop_front()
	before = now
	if frames % 10 != 0:
		return
	var viewport := get_viewport().get_viewport_rid()
	var cpu := RenderingServer.viewport_get_measured_render_time_cpu(viewport)
	var gpu := RenderingServer.viewport_get_measured_render_time_gpu(viewport)
	var draws := int(Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME))
	var primitives := int(Performance.get_monitor(Performance.RENDER_TOTAL_PRIMITIVES_IN_FRAME))
	var video := Performance.get_monitor(Performance.RENDER_VIDEO_MEM_USED) / 1048576.0
	var textures := Performance.get_monitor(Performance.RENDER_TEXTURE_MEM_USED) / 1048576.0
	var physics := Performance.get_monitor(Performance.TIME_PHYSICS_PROCESS) * 1000.0
	var pipelines := int(Performance.get_monitor(Performance.PIPELINE_COMPILATIONS_DRAW))
	var ordered := samples.duplicate()
	ordered.sort()
	var p95: float = ordered[ceili(0.95 * ordered.size()) - 1] if not ordered.is_empty() else 0.0
	report.text = "REBOT   /   VIEWPORT      F3\nCPU %s    GPU %s\nWall p95 %s    Physics %s\n%d draws    %d primitives\n%.1f MiB video    %.1f MiB textures\n%d draw pipeline compilations" % [
		_ms(cpu), _ms(gpu), _ms(p95), _ms(physics), draws, primitives, video, textures, pipelines]
	if diagnostic and frames == 130:
		print("REBOT_PROFILE ", report.text.replace("\n", " | "))
		get_tree().quit()
