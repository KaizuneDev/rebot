@tool
extends EditorDock
## Inspect a one-shot RenderingDevice submission. The two side lists are the
## incoming and outgoing graph edges of the currently selected command.

const LAYOUTS := ["Undefined", "General", "Storage", "Color", "Depth", "Depth read", "Sampled", "Copy source", "Copy target", "Resolve source", "Resolve target", "Shading rate", "Density"]
var picker := EditorFileDialog.new()
var search := LineEdit.new()
var summary := Label.new()
var commands := Tree.new()
var parents := ItemList.new()
var children_list := ItemList.new()
var changes := ItemList.new()
var rows := {}
var incoming := {}
var labels := {}
var items := {}
var focus_id := -1

func _ready() -> void:
	var layout := VBoxContainer.new()
	add_child(layout)
	var bar := HBoxContainer.new()
	layout.add_child(bar)
	var choose := Button.new()
	choose.text = "Open graph"
	choose.pressed.connect(func(): picker.popup_centered_ratio(0.72))
	bar.add_child(choose)
	picker.access = EditorFileDialog.ACCESS_FILESYSTEM
	picker.file_mode = EditorFileDialog.FILE_MODE_OPEN_FILE
	picker.add_filter("*.json", "Rebot render graph")
	picker.file_selected.connect(load_graph)
	add_child(picker)
	search.placeholder_text = "Filter pass, label or #ID"
	search.clear_button_enabled = true
	search.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	search.text_changed.connect(_filter)
	bar.add_child(search)
	summary.text = "Set REBOT_GRAPH_CAPTURE to an unused absolute directory before launching a debug build."
	summary.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	layout.add_child(summary)
	var split := HSplitContainer.new()
	split.size_flags_vertical = Control.SIZE_EXPAND_FILL
	layout.add_child(split)
	commands.columns = 3
	commands.hide_root = true
	commands.column_titles_visible = true
	commands.set_column_title(0, "Level")
	commands.set_column_title(1, "Execution order / ID")
	commands.set_column_title(2, "Transitions")
	commands.set_column_expand_ratio(1, 4)
	commands.custom_minimum_size = Vector2(300, 190) * EditorInterface.get_editor_scale()
	commands.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	commands.item_selected.connect(_inspect)
	split.add_child(commands)
	var right := VBoxContainer.new()
	right.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	split.add_child(right)
	var edges := HBoxContainer.new()
	edges.size_flags_vertical = Control.SIZE_EXPAND_FILL
	right.add_child(edges)
	for side: ItemList in [parents, children_list]:
		var column := VBoxContainer.new()
		column.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		edges.add_child(column)
		var label := Label.new()
		label.text = "Depends on" if side == parents else "Feeds into"
		column.add_child(label)
		side.size_flags_vertical = Control.SIZE_EXPAND_FILL
		side.item_activated.connect(_follow.bind(side))
		column.add_child(side)
	var heading := Label.new()
	heading.text = "Texture layout changes / mip and layer ranges"
	right.add_child(heading)
	changes.size_flags_vertical = Control.SIZE_EXPAND_FILL
	right.add_child(changes)

func _reject(message: String) -> bool:
	summary.text = message
	return false

func load_graph(path: String) -> bool:
	var file := FileAccess.open(path, FileAccess.READ)
	if not file or file.get_length() > 32 * 1024 * 1024:
		return _reject("Cannot read capture or file exceeds 32 MiB.")
	var json := JSON.new()
	if json.parse(file.get_as_text()) != OK or not json.data is Dictionary:
		return _reject("Invalid graph JSON.")
	var doc: Dictionary = json.data
	if doc.get("schema") != 1 or not doc.get("commands") is Array or doc.commands.is_empty() or doc.commands.size() > 20000:
		return _reject("Expected a version 1 capture with 1–20,000 commands.")
	var next := {}
	var inputs := {}
	var levels := 0
	var edges := 0
	var barriers := 0
	for row in doc.commands:
		if not row is Dictionary or not row.get("kind") is String or not row.get("label") is String or not row.get("textures") is Array or not row.get("next") is Array:
			return _reject("Malformed command record.")
		if not _counter(row.get("id")) or not _counter(row.get("level")) or next.has(int(row.id)):
			return _reject("Invalid command ID or level.")
		for tx in row.textures:
			if not tx is Dictionary:
				return _reject("Invalid texture transition.")
			for field in ["texture", "from", "to", "mip", "mips", "layer", "layers"]:
				if not _counter(tx.get(field)):
					return _reject("Invalid texture metadata.")
			if tx.from >= LAYOUTS.size() or tx.to >= LAYOUTS.size():
				return _reject("Unknown texture layout.")
		levels = maxi(levels, int(row.level) + 1)
		barriers += row.textures.size()
		next[int(row.id)] = row
		inputs[int(row.id)] = []
	for id in next:
		for target in next[id].next:
			if not _counter(target) or not next.has(int(target)) or next[int(target)].level <= next[id].level:
				return _reject("Invalid edge or scheduler order.")
			inputs[int(target)].append(id)
			edges += 1
	rows = next
	incoming = inputs
	labels.clear()
	for id in rows:
		var row: Dictionary = rows[id]
		labels[id] = "#%d  %s  %s" % [id, row.kind, row.label]
	summary.text = "%d commands    /    %d levels    /    %d resource edges    /    %d texture transitions" % [rows.size(), levels, edges, barriers]
	search.clear()
	_filter("")
	return true

func _counter(value: Variant) -> bool:
	return (value is float or value is int) and value >= 0 and value <= 4294967295 and value == int(value)

func _filter(term: String) -> void:
	commands.clear()
	items.clear()
	parents.clear()
	children_list.clear()
	changes.clear()
	var root := commands.create_item()
	for id in rows:
		if not term.is_empty() and not labels[id].containsn(term):
			continue
		var item := commands.create_item(root)
		items[id] = item
		item.set_metadata(0, id)
		item.set_text(0, str(int(rows[id].level)))
		item.set_text(1, labels[id])
		item.set_text(2, str(rows[id].textures.size()))
		if rows[id].kind == "compute":
			item.set_custom_color(1, get_theme_color("accent_color", "Editor"))
	if not items.is_empty():
		items.get(focus_id, root.get_first_child()).select(0)

func _inspect() -> void:
	if not commands.get_selected():
		return
	focus_id = commands.get_selected().get_metadata(0)
	for side: ItemList in [parents, children_list]:
		side.clear()
		for link in (incoming[focus_id] if side == parents else rows[focus_id].next):
			var index := side.add_item(labels[int(link)])
			side.set_item_metadata(index, int(link))
	changes.clear()
	for tx in rows[focus_id].textures:
		changes.add_item("T%d   %s → %s   mip %d:%d   layer %d:%d" % [tx.texture, LAYOUTS[int(tx.from)], LAYOUTS[int(tx.to)], tx.mip, tx.mips, tx.layer, tx.layers])

func _follow(index: int, side: ItemList) -> void:
	var id: int = side.get_item_metadata(index)
	if not items.has(id):
		search.clear()
		_filter("")
	items[id].select(0)
	commands.scroll_to_item(items[id])
