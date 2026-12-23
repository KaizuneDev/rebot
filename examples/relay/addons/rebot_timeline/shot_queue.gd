extends RefCounted
## Offline state samples, not simulation replay. No sound or gameplay side effects.
## Each job is start:end:camera with inclusive frame numbers at the sequence rate.

static func plan(args: PackedStringArray, duration: int) -> Array[Dictionary]:
	var jobs: Array[Dictionary] = []
	for option in args:
		if not option.begins_with("--shot="):
			continue
		var parts := option.trim_prefix("--shot=").split(":")
		if parts.size() != 3 or not parts[0].is_valid_int() or not parts[1].is_valid_int():
			return []
		var start := parts[0].to_int()
		var last := parts[1].to_int()
		if start < 0 or last < start or last >= duration or not parts[2] in ["cuts", "wide", "detail"]:
			return []
		jobs.append({"first": start, "last": last, "camera": parts[2]})
	if jobs.is_empty():
		jobs.append({"first": 0, "last": duration - 1, "camera": "cuts"})
	return jobs

static func _failure(tree: SceneTree, message: String) -> void:
	push_error("Shot queue: " + message)
	tree.quit(1)

static func render(sequence: Node, destination: String) -> void:
	var tree := sequence.get_tree()
	var jobs := plan(OS.get_cmdline_user_args(), sequence.duration)
	if jobs.is_empty() or not sequence.is_bound():
		_failure(tree, "Invalid frame range, camera or sequence binding.")
		return
	if DisplayServer.get_name() == "headless":
		_failure(tree, "Image output needs a graphics driver.")
		return
	if not destination.is_absolute_path() or DirAccess.make_dir_absolute(destination) != OK:
		_failure(tree, "Use a new absolute folder under an existing parent: " + destination)
		return
	sequence.pause()
	tree.paused = true
	var total := 0
	var size := Vector2i.ZERO
	for index in jobs.size():
		var job := jobs[index]
		var folder := destination.path_join("%03d-%s" % [index, job.camera])
		if DirAccess.make_dir_absolute(folder) != OK:
			_failure(tree, "Cannot create " + folder)
			return
		for frame in range(job.first, job.last + 1):
			sequence.seek_frame(frame)
			if job.camera == "wide":
				sequence.wide.make_current()
			elif job.camera == "detail":
				sequence.detail.make_current()
			await RenderingServer.frame_post_draw
			var image := sequence.get_viewport().get_texture().get_image()
			var path := folder.path_join("%06d.png" % frame)
			if not image or image.is_empty() or FileAccess.file_exists(path) or image.save_png(path) != OK:
				_failure(tree, "Cannot save " + path)
				return
			if total > 0 and size != image.get_size():
				_failure(tree, "Output resized mid-render. Restart with a fixed resolution.")
				return
			size = image.get_size()
			total += 1
			await tree.process_frame
		print("Completed shot ", index + 1, " of ", jobs.size(), ": ", folder)
	var manifest := FileAccess.open(destination.path_join("complete.json"), FileAccess.WRITE)
	if not manifest:
		_failure(tree, "Cannot write completion record")
		return
	var result := {"fps": sequence.fps, "width": size.x, "height": size.y, "jobs": jobs, "frames": total}
	if not manifest.store_string(JSON.stringify(result, "  ")):
		_failure(tree, "Cannot write completion record")
		return
	manifest.close()
	print("REBOT_SHOTS_OK frames=", total, " jobs=", jobs.size(), " size=", size)
	tree.quit()
