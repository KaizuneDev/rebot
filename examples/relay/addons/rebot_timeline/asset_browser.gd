@tool
extends EditorDock
## EditorFileSystem owns background discovery, imports, invalidation and file types.
## This view only walks its in-memory inventory, yielding between small batches.

const PAGE := 80
var entries: Dictionary = {}
var users := {}
var has_index := false
var references := ItemList.new()
var matched: Array[String] = []
var revision := 0
var page := 0
var selected := ""
var favorites: PackedStringArray
var search := LineEdit.new()
var filter := OptionButton.new()
var list := Tree.new()
var count := Label.new()
var details := Label.new()
var preview := TextureRect.new()
var star := Button.new()
var previous := Button.new()
var following := Button.new()

func _ready() -> void:
	var layout := VBoxContainer.new()
	add_child(layout)
	var bar := HFlowContainer.new()
	layout.add_child(bar)
	search.name = "SearchResources"
	search.placeholder_text = "Search path or imported type"
	search.clear_button_enabled = true
	search.custom_minimum_size.x = 220 * EditorInterface.get_editor_scale()
	search.text_changed.connect(func(_text): refresh())
	bar.add_child(search)
	for category in ["All", "Favorites", "Scenes", "Visual", "Audio", "Code", "Other"]:
		filter.add_item(category)
	filter.item_selected.connect(func(_index): refresh())
	bar.add_child(filter)
	previous.text = "Previous"
	previous.pressed.connect(func(): page -= 1; _page())
	following.text = "Next"
	following.pressed.connect(func(): page += 1; _page())
	bar.add_child(previous)
	bar.add_child(following)
	bar.add_child(count)
	var split := HSplitContainer.new()
	split.size_flags_vertical = Control.SIZE_EXPAND_FILL
	layout.add_child(split)
	list.columns = 2
	list.hide_root = true
	list.set_column_expand_ratio(0, 3)
	list.custom_minimum_size = Vector2(270, 160) * EditorInterface.get_editor_scale()
	list.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	list.item_selected.connect(_select)
	list.item_activated.connect(_open_selected)
	list.set_drag_forwarding(_drag, Callable(), Callable())
	split.add_child(list)
	var side := VBoxContainer.new()
	side.custom_minimum_size.x = 175 * EditorInterface.get_editor_scale()
	side.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	split.add_child(side)
	preview.custom_minimum_size.y = 84 * EditorInterface.get_editor_scale()
	preview.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	preview.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	side.add_child(preview)
	star.text = "Favorite"
	star.disabled = true
	star.toggle_mode = true
	star.toggled.connect(_favorite)
	side.add_child(star)
	var scroll := ScrollContainer.new()
	scroll.size_flags_vertical = Control.SIZE_EXPAND_FILL
	scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	side.add_child(scroll)
	details.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	details.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	scroll.add_child(details)
	references.tooltip_text = "Direct users of this asset. Activate a row to inspect a referring resource."
	references.visible = false
	references.custom_minimum_size.y = 80 * EditorInterface.get_editor_scale()
	references.item_activated.connect(_follow_reference)
	side.add_child(references)
	favorites = EditorInterface.get_editor_settings().get_project_metadata("rebot", "favorites", PackedStringArray())
	EditorInterface.get_resource_filesystem().filesystem_changed.connect(_changed)
	_changed()

func _changed() -> void:
	revision += 1
	_rebuild.call_deferred(revision)

func _rebuild(token: int) -> void:
	if not is_inside_tree() or token != revision:
		return
	var fs := EditorInterface.get_resource_filesystem()
	if fs.is_scanning():
		return # The next filesystem_changed will deliver the finished inventory.
	var dirs: Array[EditorFileSystemDirectory] = [fs.get_filesystem()]
	var next: Dictionary = {}
	var reverse := {}
	var supported := fs.get_filesystem().has_method("get_file_dependencies")
	var deadline := Time.get_ticks_usec() + 1500
	while not dirs.is_empty():
		var directory: EditorFileSystemDirectory = dirs.pop_back()
		if not is_instance_valid(directory):
			return
		for child in directory.get_subdir_count():
			dirs.append(directory.get_subdir(child))
		for index in directory.get_file_count():
			var path := directory.get_file_path(index)
			next[path] = String(directory.get_file_type(index))
			if supported:
				var links: PackedStringArray = directory.call("get_file_dependencies", index)
				for target in links:
					if not reverse.has(target):
						reverse[target] = {}
					reverse[target][path] = true
			if Time.get_ticks_usec() >= deadline:
				await get_tree().process_frame
				if not is_inside_tree() or revision != token or not is_instance_valid(directory) or fs.is_scanning():
					return
				deadline = Time.get_ticks_usec() + 1500
	entries = next
	users = reverse
	has_index = supported
	refresh()

func _category(kind: String) -> int:
	if kind == "PackedScene":
		return 2
	if kind.contains("Texture") or kind.contains("Material") or kind.contains("Mesh") or kind.contains("Shader"):
		return 3
	if kind.begins_with("Audio"):
		return 4
	return 5 if kind.ends_with("Script") else 6

func refresh() -> void:
	matched.clear()
	var term := search.text.strip_edges()
	for path: String in entries:
		var kind: String = entries[path]
		if filter.selected == 1 and not favorites.has(path):
			continue
		if filter.selected > 1 and filter.selected != _category(kind):
			continue
		if term.is_empty() or path.containsn(term) or kind.containsn(term):
			matched.append(path)
	matched.sort()
	page = 0
	_page()

func _page() -> void:
	list.clear()
	selected = ""
	star.disabled = true
	references.clear()
	references.visible = false
	preview.texture = null
	details.text = "Select a resource to inspect its dependencies."
	var root := list.create_item()
	var start := page * PAGE
	for i in range(start, mini(start + PAGE, matched.size())):
		var path := matched[i]
		var row := list.create_item(root)
		row.set_text(0, path.trim_prefix("res://"))
		row.set_text(1, entries[path])
		row.set_metadata(0, path)
		row.set_tooltip_text(0, path)
	previous.disabled = page == 0
	following.disabled = start + PAGE >= matched.size()
	count.text = "%d resources   /   page %d" % [matched.size(), page + 1]

func _favorite(enabled: bool) -> void:
	if selected.is_empty():
		return
	if enabled and not favorites.has(selected):
		favorites.append(selected)
	elif not enabled:
		favorites.remove_at(favorites.find(selected))
	EditorInterface.get_editor_settings().set_project_metadata("rebot", "favorites", favorites)
	if filter.selected == 1:
		refresh.call_deferred()

func _select() -> void:
	selected = list.get_selected().get_metadata(0)
	star.disabled = false
	star.set_pressed_no_signal(favorites.has(selected))
	preview.texture = null
	details.text = selected + "\n"
	for reference in ResourceLoader.get_dependencies(selected):
		var parts := reference.split("::")
		var path := parts[0]
		if path.begins_with("uid://"):
			var uid := ResourceUID.text_to_id(path)
			if ResourceUID.has_id(uid):
				path = ResourceUID.get_id_path(uid)
			elif parts.size() > 2:
				path = parts[2]
		details.text += ("" if FileAccess.file_exists(path) else "Missing: ") + path + "\n"
	references.clear()
	if has_index:
		var sources: Array = users.get(selected, {}).keys()
		sources.sort()
		details.text += "\nDirect users: %d" % sources.size()
		for source: String in sources:
			var index := references.add_item(source.trim_prefix("res://"))
			references.set_item_metadata(index, source)
	references.visible = references.item_count > 0
	if DisplayServer.get_name() != "headless":
		EditorInterface.get_resource_previewer().queue_resource_preview(selected, self, &"_preview", revision)

func _follow_reference(index: int) -> void:
	var target: String = references.get_item_metadata(index)
	if not entries.has(target):
		return
	filter.select(0)
	search.text = target
	refresh()
	var position := matched.find(target)
	if position >= 0:
		page = floori(float(position) / PAGE)
		_page()
		list.get_root().get_child(position % PAGE).select(0)

func _preview(path: String, texture: Texture2D, _small: Texture2D, token: int) -> void:
	if is_inside_tree() and selected == path and token == revision:
		preview.texture = texture

func _drag(at: Vector2) -> Variant:
	var item := list.get_item_at_position(at)
	if not item:
		return null
	return {"type": "files", "files": PackedStringArray([item.get_metadata(0)]), "from": list}

func _open_selected() -> void:
	if entries.get(selected) == "PackedScene":
		EditorInterface.open_scene_from_path(selected)
	elif ResourceLoader.exists(selected):
		EditorInterface.edit_resource(load(selected))
