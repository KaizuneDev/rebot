extends SceneTree
## Run with --path <built Relay> --rendering-method forward_plus --script <this file>.
## Readback and sync are intentional in this test only, never on the gameplay path.

const KERNEL := """#version 460
#extension GL_EXT_ray_query : require
layout(local_size_x=2) in;
layout(set=0, binding=0) uniform accelerationStructureEXT scene;
layout(set=0, binding=1, std430) buffer Result { uint visible[]; } out_data;
void main() {
    uint i = gl_GlobalInvocationID.x;
    vec3 origin = vec3(float(i) * 8.0, 0, 4);
    rayQueryEXT q;
    rayQueryInitializeEXT(q, scene, gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsOpaqueEXT,
                         255, origin, 0.001, vec3(0,0,-1), 12.0);
    while (rayQueryProceedEXT(q)) {}
    out_data.visible[i] = uint(rayQueryGetIntersectionTypeEXT(q, true) != gl_RayQueryCommittedIntersectionNoneEXT);
}
"""

var rd: RenderingDevice
var resources: Array[RID] = []

func _initialize() -> void:
	call_deferred("_check")

func _keep(id: RID) -> RID:
	if id.is_valid():
		resources.append(id)
	return id

func _check() -> void:
	var global_rd := RenderingServer.get_rendering_device()
	if not global_rd or not global_rd.has_feature(RenderingDevice.SUPPORTS_RAY_QUERY):
		print("REBOT_VISIBILITY_SKIP raster fallback: no ray queries")
		quit()
		return
	rd = RenderingServer.create_local_rendering_device()
	if not rd or not rd.has_feature(RenderingDevice.SUPPORTS_RAY_QUERY):
		push_error("No query-capable local rendering device")
		quit(1)
		return
	var relay := (load("res://Relay.tscn") as PackedScene).instantiate()
	var mesh: Mesh = relay.get_node("Rig/Star").mesh
	var ok := _trace(mesh.get_faces())
	relay.free()
	resources.reverse()
	for rid in resources:
		rd.free_rid(rid)
	rd.free()
	if not ok:
		push_error("Unexpected ray intersection or dependency failure")
	quit(0 if ok else 1)

func _trace(vertices: PackedVector3Array) -> bool:
	var source := RDShaderSource.new()
	source.source_compute = KERNEL
	var spv := rd.shader_compile_spirv_from_source(source)
	if not spv.compile_error_compute.is_empty():
		push_error(spv.compile_error_compute)
		return false
	var shader := _keep(rd.shader_create_from_spirv(spv))
	if not shader.is_valid():
		return false
	var geom := RDAccelerationStructureGeometry.new()
	var data := vertices.to_byte_array()
	geom.vertex_buffer = _keep(rd.vertex_buffer_create(data.size(), data,
			RenderingDevice.BUFFER_CREATION_DEVICE_ADDRESS_BIT |
			RenderingDevice.BUFFER_CREATION_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT))
	geom.vertex_format = RenderingDevice.DATA_FORMAT_R32G32B32_SFLOAT
	geom.vertex_stride = 12
	geom.vertex_count = vertices.size()
	geom.flags = RenderingDevice.ACCELERATION_STRUCTURE_GEOMETRY_OPAQUE_BIT
	var blas := _keep(rd.blas_create([geom], 0))
	var tlas := _keep(rd.tlas_create(1, 0))
	if not blas.is_valid() or not tlas.is_valid() or rd.blas_build(blas) != OK:
		return false
	var instance := RDAccelerationStructureInstance.new()
	instance.blas = blas
	var output := _keep(rd.storage_buffer_create(8))
	var scene := RDUniform.new()
	scene.uniform_type = RenderingDevice.UNIFORM_TYPE_ACCELERATION_STRUCTURE
	scene.binding = 0
	scene.add_id(tlas)
	var hits := RDUniform.new()
	hits.uniform_type = RenderingDevice.UNIFORM_TYPE_STORAGE_BUFFER
	hits.binding = 1
	hits.add_id(output)
	var pipeline := _keep(rd.compute_pipeline_create(shader))
	var bindings := _keep(rd.uniform_set_create([scene, hits], shader, 0))
	if not pipeline.is_valid() or not bindings.is_valid():
		return false
	for step in 4:
		instance.transform = Transform3D(Basis.IDENTITY, Vector3(8 * (step % 2), 0, 0))
		if rd.tlas_build(tlas, [instance]) != OK:
			return false
		rd.buffer_clear(output, 0, 8)
		var commands := rd.compute_list_begin()
		rd.compute_list_bind_compute_pipeline(commands, pipeline)
		rd.compute_list_bind_uniform_set(commands, bindings, 0)
		rd.compute_list_dispatch(commands, 1, 1, 1)
		rd.compute_list_end()
		rd.submit()
		rd.sync()
		var result := rd.buffer_get_data(output).to_int32_array()
		if result != PackedInt32Array([1 - step % 2, step % 2]):
			print("Unexpected GPU result: ", result)
			return false
	print("REBOT_VISIBILITY_OK vertices=", vertices.size(), " transforms=4 rays=8 device=", rd.get_device_name())
	return true
