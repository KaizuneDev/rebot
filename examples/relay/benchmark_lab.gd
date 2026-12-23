extends Node3D
## Single surface, one indirect draw. The command layout is documented by RenderingServer.
## The kernel writes only instanceCount; the mesh supplies indexCount and offsets.

const RADIUS := 0.5
const KERNEL := """#version 450
layout(local_size_x = 64) in;
layout(set=0, binding=0, std430) readonly buffer Positions { float input_xyz[]; };
layout(set=0, binding=1, std430) writeonly buffer OutputRows { vec4 rows[]; };
layout(set=0, binding=2, std430) buffer Draw { uint cmd[]; };
layout(push_constant, std430) uniform View { vec4 planes[6]; uvec4 limits; };
void main() {
    uint i = gl_GlobalInvocationID.x * 3u;
    if (gl_GlobalInvocationID.x >= limits.x) return;
    vec3 p = vec3(input_xyz[i], input_xyz[i + 1u], input_xyz[i + 2u]);
    for (int k = 0; k < 6; ++k) {
        if (dot(planes[k], vec4(p, 1.0)) > 0.5) return;
    }
    uint base = atomicAdd(cmd[1], 1u) * 3u;
    rows[base] = vec4(1,0,0,p.x);
    rows[base+1u] = vec4(0,1,0,p.y);
    rows[base+2u] = vec4(0,0,1,p.z);
}
"""

# Rendering-thread state, separate from scene lifetime. The global RD owns submission.
class VisibilityPass extends RefCounted:
	var rd: RenderingDevice
	var shader := RID()
	var pipeline := RID()
	var source := RID()
	var descriptors := RID()
	var output := RID()
	var command := RID()
	var capacity: int

	func initialize(batch: RID, count: int, ready: Callable) -> void:
		rd = RenderingServer.get_rendering_device()
		capacity = count
		output = RenderingServer.multimesh_get_buffer_rd_rid(batch)
		command = RenderingServer.multimesh_get_command_buffer_rd_rid(batch)
		if not output.is_valid() or not command.is_valid():
			ready.call_deferred(false)
			return
		var code := RDShaderSource.new()
		code.source_compute = KERNEL
		var spirv := rd.shader_compile_spirv_from_source(code)
		if not spirv.compile_error_compute.is_empty():
			push_warning(spirv.compile_error_compute)
			ready.call_deferred(false)
			return
		shader = rd.shader_create_from_spirv(spirv)
		if shader.is_valid():
			pipeline = rd.compute_pipeline_create(shader)
		source = rd.storage_buffer_create(capacity * 12)
		if not pipeline.is_valid() or not source.is_valid():
			ready.call_deferred(false)
			return
		var bindings: Array[RDUniform] = []
		for buffer: RID in [source, output, command]:
			var u := RDUniform.new()
			u.binding = bindings.size()
			u.uniform_type = RenderingDevice.UNIFORM_TYPE_STORAGE_BUFFER
			u.add_id(buffer)
			bindings.append(u)
		descriptors = rd.uniform_set_create(bindings, shader, 0)
		ready.call_deferred(descriptors.is_valid())

	func dispatch(points: PackedByteArray, planes: PackedByteArray, validate: Callable) -> void:
		rd.buffer_update(source, 0, points.size(), points)
		rd.buffer_update(command, 4, 4, PackedByteArray([0, 0, 0, 0]))
		rd.draw_command_begin_label("Relay / Frustum compact", Color.CYAN)
		var list := rd.compute_list_begin()
		rd.compute_list_bind_compute_pipeline(list, pipeline)
		rd.compute_list_bind_uniform_set(list, descriptors, 0)
		rd.compute_list_set_push_constant(list, planes, planes.size())
		rd.compute_list_dispatch(list, ceili(capacity / 64.0), 1, 1)
		rd.compute_list_end()
		rd.draw_command_end_label()
		# Verification only: never stall on readback during normal play or profiling.
		if validate.is_valid():
			var count := rd.buffer_get_data(command, 4, 4).decode_u32(0)
			var rows := rd.buffer_get_data(output).to_float32_array()
			validate.call_deferred(count, rows)

	func release() -> void:
		for handle: RID in [descriptors, pipeline, shader, source]:
			if handle.is_valid():
				rd.free_rid(handle)

var gpu: VisibilityPass
var batch := RID()
var instance := RID()
var mesh := BoxMesh.new()
var active := false
var capacity: int
var frames := 0
var verify := "--verify-lab" in OS.get_cmdline_user_args()
var verify_count := 0
var rotation_time := 0.0

func _ready() -> void:
	capacity = $Simulation.Population()
	mesh.size = Vector3(0.34, 0.8, 0.34)
	var surface := StandardMaterial3D.new()
	surface.albedo_color = Color("25dcb7")
	surface.metallic = 0.34
	mesh.material = surface
	var hardware := RenderingServer.get_rendering_device() != null and RenderingServer.get_current_rendering_method() == "forward_plus"
	_allocate(hardware and not "--cpu-lab" in OS.get_cmdline_user_args())

func _allocate(indirect: bool) -> void:
	batch = RenderingServer.multimesh_create()
	RenderingServer.multimesh_allocate_data(batch, capacity, RenderingServer.MULTIMESH_TRANSFORM_3D, false, false, indirect)
	RenderingServer.multimesh_set_mesh(batch, mesh.get_rid())
	RenderingServer.multimesh_set_custom_aabb(batch, AABB(Vector3(-66, -1, -66), Vector3(132, 4, 132)))
	if indirect:
		gpu = VisibilityPass.new()
		RenderingServer.call_on_render_thread(gpu.initialize.bind(batch, capacity, _activate))
	else:
		_activate(true)

func _activate(ok: bool) -> void:
	if not is_inside_tree():
		return
	if not ok:
		push_warning("Indirect drawing unavailable. Falling back to CPU visibility.")
		_release()
		_allocate(false)
		return
	active = true
	instance = RenderingServer.instance_create2(batch, get_world_3d().scenario)
	RenderingServer.instance_geometry_set_cast_shadows_setting(instance, RenderingServer.SHADOW_CASTING_SETTING_OFF)
	$Hint.text = "REBOT    /    %d AGENTS      •      %s      /      F3   Profile      Esc   Return" % [capacity, "GPU INDIRECT" if gpu else "CPU COMPACT"]

func _process(delta: float) -> void:
	if Input.is_action_just_pressed("ui_cancel"):
		get_tree().change_scene_to_file("res://Relay.tscn")
		return
	if not active:
		return
	frames += 1
	rotation_time += delta
	$View.look_at(Vector3(10 * sin(rotation_time * 0.36), 1, -4))
	var frustum: Array[Plane] = $View.get_frustum()
	var points: PackedVector3Array = $Simulation.Snapshot()
	var check := verify and frames in [8, 23, 46]
	var expected := PackedVector3Array()
	if not gpu or check:
		for p in points:
			var inside := true
			for plane in frustum:
				if plane.distance_to(p) > RADIUS:
					inside = false
					break
			if inside:
				expected.append(p)
	if gpu:
		var constants := PackedFloat32Array()
		for plane in frustum:
			constants.append_array(PackedFloat32Array([plane.normal.x, plane.normal.y, plane.normal.z, -plane.d]))
		var done := _check.bind(expected) if check else Callable()
		var push := constants.to_byte_array()
		push.append_array(PackedInt32Array([capacity, 0, 0, 0]).to_byte_array())
		RenderingServer.call_on_render_thread(gpu.dispatch.bind(points.to_byte_array(), push, done))
	else:
		var rows := PackedFloat32Array()
		rows.resize(capacity * 12)
		for i in expected.size():
			var base := i * 12
			rows[base] = 1
			rows[base + 5] = 1
			rows[base + 10] = 1
			rows[base + 3] = expected[i].x
			rows[base + 7] = expected[i].y
			rows[base + 11] = expected[i].z
		RenderingServer.multimesh_set_buffer(batch, rows)
		RenderingServer.multimesh_set_visible_instances(batch, expected.size())
		if check:
			# The dummy rendering server stores neither instance data nor counts.
			if DisplayServer.get_name() == "headless":
				_check(expected.size(), rows, expected)
			else:
				_check(RenderingServer.multimesh_get_visible_instances(batch), RenderingServer.multimesh_get_buffer(batch), expected)

func _check(count: int, rows: PackedFloat32Array, expected: PackedVector3Array) -> void:
	var missing := {}
	for p in expected:
		missing[p] = true
	if count >= capacity or count <= 0 or count != expected.size() or rows.size() < count * 12:
		push_error("Visible count %d, expected %d of %d" % [count, expected.size(), capacity])
		get_tree().quit(1)
		return
	for i in count:
		var b := i * 12
		var position := Vector3(rows[b+3], rows[b+7], rows[b+11])
		if not missing.erase(position) or rows[b] != 1 or rows[b+5] != 1 or rows[b+10] != 1:
			push_error("Incorrect or duplicate compacted transform")
			get_tree().quit(1)
			return
	verify_count += 1
	if verify_count == 3:
		print("REBOT_LAB_OK path=", "gpu" if gpu else "cpu", " total=", capacity, " visible=", count, " readbacks=", verify_count if gpu else 0)
		get_tree().quit()

func _release() -> void:
	active = false
	if gpu:
		RenderingServer.call_on_render_thread(gpu.release)
		gpu = null
	if instance.is_valid():
		RenderingServer.free_rid(instance)
	if batch.is_valid():
		RenderingServer.free_rid(batch)

func _exit_tree() -> void:
	_release()
