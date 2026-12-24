/**************************************************************************/
/*  project_hub.cpp                                                       */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

// SPDX-License-Identifier: MIT
// Copyright (c) Rebot contributors

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/object/callable_mp.h"
#include "core/os/os.h"
#include "core/version.h"
#include "editor/editor_string_names.h"
#include "editor/file_system/editor_paths.h"
#include "editor/gui/editor_file_dialog.h"
#include "editor/project_manager/hub_downloads.h"
#include "editor/project_manager/project_list.h"
#include "editor/project_manager/project_manager.h"
#include "editor/project_manager/project_operations.h"
#include "editor/settings/editor_settings.h"
#include "editor/themes/editor_scale.h"
#include "editor/themes/editor_theme_manager.h"
#include "editor/themes/rebot_palette.h"
#include "scene/gui/flow_container.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/link_button.h"
#include "scene/gui/option_button.h"
#include "scene/gui/panel_container.h"
#include "scene/gui/texture_rect.h"
#include "scene/resources/style_box_flat.h"

namespace {
Ref<StyleBoxFlat> hub_surface(Color p_color, int p_space, int p_radius = 8, Color p_stroke = Color(0, 0, 0, 0)) {
	Ref<StyleBoxFlat> style;
	style.instantiate();
	style->set_bg_color(p_color);
	style->set_corner_radius_all(p_radius * EDSCALE);
	style->set_content_margin_all(p_space * EDSCALE);
	if (p_stroke.a > 0) {
		style->set_border_width_all(MAX(1, int(EDSCALE)));
		style->set_border_color(p_stroke);
	}
	return style;
}

Label *hub_label(Control *p_parent, const String &p_text, const StringName &p_style = "HubBody") {
	Label *label = memnew(Label(p_text));
	label->set_theme_type_variation(p_style);
	label->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	label->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	p_parent->add_child(label);
	return label;
}

Button *hub_button(Control *p_parent, const String &p_text, const Callable &p_action, const StringName &p_style = "HubAction") {
	Button *button = memnew(Button);
	button->set_text(p_text);
	button->set_theme_type_variation(p_style);
	button->connect(SceneStringName(pressed), p_action);
	p_parent->add_child(button);
	return button;
}

VBoxContainer *hub_block(Control *p_parent) {
	PanelContainer *panel = memnew(PanelContainer);
	panel->set_theme_type_variation("HubBlock");
	panel->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	p_parent->add_child(panel);
	VBoxContainer *column = memnew(VBoxContainer);
	column->add_theme_constant_override("separation", 12 * EDSCALE);
	panel->add_child(column);
	return column;
}
} // namespace

void ProjectManager::_apply_hub_theme() {
	const RebotPalette c = RebotPalette::get(EditorThemeManager::is_dark_theme());
	background_panel->add_theme_style_override("panel", hub_surface(c.rail, 0, 0));
	hub_rail->add_theme_style_override("panel", hub_surface(c.rail, 12, 0));
	main_view_container->add_theme_style_override("panel", hub_surface(c.canvas, 22));
	theme->set_type_variation("HubBlock", "PanelContainer");
	theme->set_color("font_disabled_color", "Button", c.muted);
	// The original wordmark has white lettering in both modes.
	if (!EditorThemeManager::is_dark_theme()) {
		title_bar_logo->add_theme_style_override("normal", hub_surface(RebotPalette::get(true).rail, 3, 6));
		title_bar_logo->set_flat(false);
	} else {
		title_bar_logo->remove_theme_style_override("normal");
		title_bar_logo->set_flat(true);
	}
	theme->set_stylebox("panel", "HubBlock", hub_surface(c.panel, 18, 12, c.stroke));
	theme->set_stylebox("card", "ProjectList", hub_surface(c.panel, 0, 9, c.stroke));
	theme->set_stylebox("selected", "ProjectList", hub_surface(c.selected, 0, 9, c.accent));
	theme->set_stylebox("hover_pressed", "ProjectList", hub_surface(c.selected, 0, 9, c.accent));
	theme->set_stylebox("hovered", "ProjectList", hub_surface(c.raised, 0, 9, c.stroke));
	const int base_size = theme->get_default_font_size();
	auto typography = [&](const StringName &p_name, Color p_color, int p_extra, bool p_bold) {
		theme->set_type_variation(p_name, "Label");
		theme->set_color("font_color", p_name, p_color);
		theme->set_font_size("font_size", p_name, base_size + p_extra * EDSCALE);
		if (p_bold) {
			theme->set_font("font", p_name, theme->get_font("bold", EditorStringName(EditorFonts)));
		}
	};
	typography("HubHeading", c.text, 12, true);
	typography("HubTitle", c.text, 4, true);
	typography("HubKicker", c.highlight, -1, true);
	typography("HubBody", c.muted, 0, false);
	typography("HubSuccess", c.success, 0, false);
	typography("HubError", c.error, 0, false);
	for (const StringName &type : { StringName("HubAction"), StringName("HubNavigation"), StringName("HubPrimary"), StringName("HubTile") }) {
		const bool nav = type == SNAME("HubNavigation");
		const bool primary = type == SNAME("HubPrimary");
		const bool tile = type == SNAME("HubTile");
		const Color normal = primary ? c.action : (nav ? c.rail : (tile ? c.panel : c.raised));
		const int pad = tile ? 15 : 10;
		theme->set_type_variation(type, "Button");
		theme->set_stylebox("normal", type, hub_surface(normal, pad, 8, tile ? c.stroke : normal));
		theme->set_stylebox("hover", type, hub_surface(normal.lerp(c.accent, 0.14), pad, 8, tile ? c.accent : normal));
		theme->set_stylebox("pressed", type, hub_surface(primary ? c.action.darkened(0.15) : c.selected, pad));
		theme->set_stylebox("hover_pressed", type, theme->get_stylebox("pressed", type));
		for (const char *state : { "font_color", "font_hover_color", "font_pressed_color", "font_hover_pressed_color", "font_focus_color" }) {
			const Color ink = String(state).contains("pressed") ? c.accent : c.text;
			theme->set_color(state, type, primary ? Color(1, 1, 1) : ink);
		}
		theme->set_color("icon_normal_color", type, primary ? Color(1, 1, 1) : c.muted);
		theme->set_color("icon_pressed_color", type, c.accent);
	}
}

void ProjectManager::_build_hub() {
	auto page = [&](MainViewTab p_id, const String &p_name) {
		ScrollContainer *scroll = memnew(ScrollContainer);
		scroll->set_horizontal_scroll_mode(ScrollContainer::SCROLL_MODE_DISABLED);
		_add_main_view(p_id, p_name, Ref<Texture2D>(), scroll);
		VBoxContainer *content = memnew(VBoxContainer);
		content->set_h_size_flags(SIZE_EXPAND_FILL);
		content->add_theme_constant_override("separation", 18 * EDSCALE);
		scroll->add_child(content);
		return content;
	};
	VBoxContainer *home = page(MAIN_VIEW_HOME, TTRC("Home"));
	VBoxContainer *templates = page(MAIN_VIEW_TEMPLATES, TTRC("Templates"));
	VBoxContainer *library = page(MAIN_VIEW_LIBRARY, TTRC("Asset Library"));
	VBoxContainer *downloads = page(MAIN_VIEW_DOWNLOADS, TTRC("Downloads"));
	hub_label(downloads, TTRC("Downloads and updates"), "HubHeading");
	hub_label(downloads, TTRC("Queue a direct ZIP link (up to 1 GiB, no redirects). Pausing the queue lets the active transfer finish. Closing the Hub cancels pending work."));
	hub_block(downloads)->add_child(memnew(HubDownloads));
	LinkButton *releases = memnew(LinkButton);
	releases->set_text(TTRC("Browse official Rebot releases"));
	releases->set_uri("https://github.com/KaizuneDev/rebot/releases");
	releases->set_h_size_flags(SIZE_SHRINK_BEGIN);
	downloads->add_child(releases);
	VBoxContainer *settings = page(MAIN_VIEW_SETTINGS, TTRC("Settings"));
	main_view_toggles->move_child(main_view_toggle_map[MAIN_VIEW_HOME], 0);
	main_view_toggle_map[MAIN_VIEW_ASSETLIB]->hide(); // Optional catalog opened from the library.
	Control *spring = memnew(Control);
	spring->set_v_size_flags(SIZE_EXPAND_FILL);
	main_view_toggles->add_child(spring);
	main_view_toggles->move_child(main_view_toggle_map[MAIN_VIEW_SETTINGS], -1);
	donate_btn->reparent(settings);
	const Callable navigate = callable_mp(this, &ProjectManager::_select_main_view);
	const Callable create = callable_mp(this, &ProjectManager::_create_from_template);

	HBoxContainer *hero = memnew(HBoxContainer);
	hub_block(home)->add_child(hero);
	VBoxContainer *welcome = memnew(VBoxContainer);
	welcome->set_alignment(BoxContainer::ALIGNMENT_CENTER);
	welcome->set_h_size_flags(SIZE_EXPAND_FILL);
	welcome->add_theme_constant_override("separation", 12 * EDSCALE);
	hero->add_child(welcome);
	hub_label(welcome, "REBOT ENGINE    /    " + String(GODOT_VERSION_FULL_CONFIG), "HubKicker");
	hub_label(welcome, TTRC("Welcome to Rebot"), "HubHeading");
	hub_label(welcome, TTRC("Start a new scene or bring an existing project into your workspace."));
	HFlowContainer *actions = memnew(HFlowContainer);
	actions->add_theme_constant_override("h_separation", 10 * EDSCALE);
	welcome->add_child(actions);
	hub_create = hub_button(actions, TTRC("New project"), callable_mp(this, &ProjectManager::_new_project), "HubPrimary");
	hub_import = hub_button(actions, TTRC("Open existing"), callable_mp(this, &ProjectManager::_import_project));
	hub_art = memnew(TextureRect);
	hub_art->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
	hub_art->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
	hub_art->set_h_size_flags(SIZE_EXPAND_FILL);
	hub_art->set_stretch_ratio(0.72);
	hub_art->set_custom_minimum_size(Size2(0, 174 * EDSCALE));
	hero->add_child(hub_art);

	HBoxContainer *start = memnew(HBoxContainer);
	home->add_child(start);
	hub_label(start, TTRC("Quick start"), "HubTitle");
	hub_button(start, TTRC("Browse templates"), navigate.bind(int(MAIN_VIEW_TEMPLATES)), "HubNavigation");
	HBoxContainer *starters = memnew(HBoxContainer);
	starters->add_theme_constant_override("separation", 12 * EDSCALE);
	home->add_child(starters);
	hub_label(templates, TTRC("Project templates"), "HubHeading");
	hub_label(templates, TTRC("Included with Rebot. Choose a starting scene, then set its location, language and renderer."));
	const PackedStringArray names = ProjectOperations::template_names();
	for (int i = 0; i < names.size(); ++i) {
		if (i == 0 || i == 1 || i == 6) {
			Button *tile = hub_button(starters, names[i], create.bind(i), "HubTile");
			tile->set_h_size_flags(SIZE_EXPAND_FILL);
			tile->set_clip_text(true);
			tile->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);
			tile->set_tooltip_text(ProjectOperations::template_description(i));
			tile->set_button_icon(theme->get_icon(i == 0 ? "Grid" : (i == 1 ? "MeshInstance3D" : "Camera"), EditorStringName(EditorIcons)));
		}
		HBoxContainer *row = memnew(HBoxContainer);
		hub_block(templates)->add_child(row);
		VBoxContainer *info = memnew(VBoxContainer);
		info->set_h_size_flags(SIZE_EXPAND_FILL);
		row->add_child(info);
		hub_label(info, names[i], "HubTitle");
		hub_label(info, ProjectOperations::template_description(i));
		hub_button(row, TTRC("Use template"), create.bind(i))->set_v_size_flags(SIZE_SHRINK_CENTER);
	}
	HBoxContainer *recent_heading = memnew(HBoxContainer);
	home->add_child(recent_heading);
	hub_label(recent_heading, TTRC("Recently edited"), "HubTitle");
	hub_button(recent_heading, TTRC("All projects"), navigate.bind(int(MAIN_VIEW_PROJECTS)), "HubNavigation");
	hub_recents = memnew(VBoxContainer);
	home->add_child(hub_recents);
	project_list->connect(ProjectList::SIGNAL_LIST_CHANGED, callable_mp(this, &ProjectManager::_refresh_recents));
	LinkButton *docs = memnew(LinkButton);
	docs->set_text(TTRC("Rebot documentation and examples"));
	docs->set_uri("https://github.com/KaizuneDev/rebot#readme");
	docs->set_h_size_flags(SIZE_SHRINK_BEGIN);
	home->add_child(docs);

	hub_label(library, TTRC("Asset Library"), "HubHeading");
	VBoxContainer *local = hub_block(library);
	hub_label(local, TTRC("Local packages"), "HubTitle");
	hub_label(local, TTRC("Install a downloaded project ZIP or register an unpacked project. No connection required."));
	hub_button(local, TTRC("Import project or ZIP"), callable_mp(this, &ProjectManager::_import_project))->set_h_size_flags(SIZE_SHRINK_BEGIN);
	if (asset_library) {
		VBoxContainer *online = hub_block(library);
		hub_label(online, TTRC("Community catalog"), "HubTitle");
		hub_label(online, TTRC("Opening the Godot catalog enables online access and sends requests to the asset service. Check each asset's license before use."));
		hub_button(online, TTRC("Go online and browse"), callable_mp(this, &ProjectManager::_open_asset_library_confirmed))->set_h_size_flags(SIZE_SHRINK_BEGIN);
	}

	hub_label(settings, TTRC("Settings"), "HubHeading");
	VBoxContainer *general = hub_block(settings);
	hub_label(general, TTRC("General"), "HubTitle");
	auto preference = [&](Control *p_parent, const String &p_title, const String &p_key, const PackedStringArray &p_options) {
		HBoxContainer *row = memnew(HBoxContainer);
		p_parent->add_child(row);
		hub_label(row, p_title);
		OptionButton *options = memnew(OptionButton);
		for (const String &name : p_options) {
			options->add_item(name);
		}
		options->select(CLAMP(int(EDITOR_GET(p_key)), 0, p_options.size() - 1));
		options->set_custom_minimum_size(Size2(195 * EDSCALE, 0));
		options->connect(SceneStringName(item_selected), callable_mp(this, &ProjectManager::_save_hub_option).bind(p_key));
		row->add_child(options);
	};
	preference(general, TTRC("Hub theme"), "project_manager/hub_theme", { "Rebot Dark", "Rebot Light", TTRC("Follow System") });
	preference(general, TTRC("Start page"), "project_manager/start_page", { TTRC("Home"), TTRC("Projects") });
	hub_button(general, TTRC("Language, interface scale and network access"), callable_mp(this, &ProjectManager::_show_quick_settings));
	VBoxContainer *locations = hub_block(settings);
	hub_label(locations, TTRC("Projects"), "HubTitle");
	preference(locations, TTRC("Default template"), "project_manager/project_template", names);
	hub_label(locations, TTRC("Default project location. Existing projects will not be moved."));
	HBoxContainer *path = memnew(HBoxContainer);
	locations->add_child(path);
	hub_location = memnew(LineEdit);
	hub_location->set_h_size_flags(SIZE_EXPAND_FILL);
	hub_location->set_accessibility_name(TTRC("Default project location"));
	path->add_child(hub_location);
	hub_button(path, TTRC("Browse"), callable_mp(this, &ProjectManager::_browse_location));
	hub_button(path, TTRC("Apply"), callable_mp(this, &ProjectManager::_apply_location), "HubPrimary");
	hub_path_message = hub_label(locations, "");
	hub_picker = memnew(EditorFileDialog);
	hub_picker->set_access(EditorFileDialog::ACCESS_FILESYSTEM);
	hub_picker->set_file_mode(EditorFileDialog::FILE_MODE_OPEN_DIR);
	hub_picker->connect("dir_selected", callable_mp(hub_location, &LineEdit::set_text));
	add_child(hub_picker);
	hub_button(locations, TTRC("Scan a folder for projects"), callable_mp(this, &ProjectManager::_scan_projects));
	hub_label(settings, TTR("Configuration: ") + EditorPaths::get_singleton()->get_config_dir());
	hub_label(settings, TTR("Cache: ") + EditorPaths::get_singleton()->get_cache_dir());
	settings->move_child(donate_btn, -1);
	donate_btn->set_h_size_flags(SIZE_SHRINK_BEGIN);
}

void ProjectManager::_refresh_recents() {
	if (current_main_view != MAIN_VIEW_HOME) {
		return;
	}
	while (hub_recents->get_child_count()) {
		Node *old = hub_recents->get_child(0);
		hub_recents->remove_child(old);
		old->queue_free();
	}
	Vector<int> order;
	for (int i = 0; i < project_list->_projects.size(); i++) {
		const ProjectList::Item &project = project_list->_projects[i];
		if (project.missing) {
			continue;
		}
		int pos = 0;
		while (pos < order.size() && project_list->_projects[order[pos]].last_edited >= project.last_edited) {
			pos++;
		}
		order.insert(pos, i);
		if (order.size() > 5) {
			order.resize(5);
		}
	}
	if (order.is_empty()) {
		VBoxContainer *empty = hub_block(hub_recents);
		hub_label(empty, TTRC("Your first project starts here"), "HubTitle");
		hub_label(empty, TTRC("Choose a starter above or scan a folder to find existing projects on this device."));
		hub_button(empty, TTRC("Scan folder"), callable_mp(this, &ProjectManager::_scan_projects))->set_h_size_flags(SIZE_SHRINK_BEGIN);
	}
	for (int idx : order) {
		const ProjectList::Item &item = project_list->_projects[idx];
		Button *recent = hub_button(hub_recents, item.project_name + "     /     " + item.get_last_edited_string() + "     /     " + item.path,
				callable_mp(this, &ProjectManager::_open_recent).bind(item.path), "HubTile");
		recent->set_auto_translate_mode(AUTO_TRANSLATE_MODE_DISABLED);
		recent->set_text_alignment(HORIZONTAL_ALIGNMENT_LEFT);
		recent->set_clip_text(true);
		recent->set_tooltip_text(item.path);
	}
}

void ProjectManager::_open_recent(const String &p_path) {
	_select_main_view(MAIN_VIEW_PROJECTS);
	hub_favorites->set_pressed(false);
	search_box->clear();
	project_list->set_search_term("");
	project_list->sort_projects();
	for (int i = 0; i < project_list->_projects.size(); ++i) {
		if (project_list->_projects[i].path == p_path) {
			project_list->select_project(i);
			_open_selected_projects_check_recovery_mode();
			return;
		}
	}
}

void ProjectManager::_save_hub_option(int p_index, const String &p_key) {
	EditorSettings::get_singleton()->set_setting(p_key, p_index);
	EditorSettings::save();
	if (p_key == "project_manager/hub_theme") {
		_update_theme();
	}
}

void ProjectManager::_system_theme_changed() {
	if (int(EDITOR_GET("project_manager/hub_theme")) == 2) {
		callable_mp(this, &ProjectManager::_update_theme).call_deferred(false);
	}
}

void ProjectManager::_browse_location() {
	hub_picker->set_current_dir(ProjectOperations::get_default_project_path());
	hub_picker->popup_file_dialog();
}

void ProjectManager::_apply_location() {
	if (ProjectOperations::set_default_project_path(hub_location->get_text()) != OK) {
		hub_path_message->set_theme_type_variation("HubError");
		hub_path_message->set_text(TTRC("Choose a writable absolute folder. Your previous location has not changed."));
		return;
	}
	EditorSettings::save();
	hub_location->set_text(ProjectOperations::get_default_project_path());
	scan_dir->set_current_dir(hub_location->get_text());
	hub_path_message->set_theme_type_variation("HubSuccess");
	hub_path_message->set_text(TTRC("Location saved for new projects."));
}

void ProjectManager::_set_hub_cards(bool p_cards) {
	EditorSettings::get_singleton()->set_setting("project_manager/project_cards", p_cards);
	EditorSettings::save();
	project_list->update_columns();
}

void ProjectManager::_set_hub_favorites(bool p_favorites) {
	project_list->favorites_only = p_favorites;
	project_list->sort_projects();
	_update_project_buttons();
}

#if defined(WINDOWS_ENABLED) || defined(MACOS_ENABLED) || defined(LINUXBSD_ENABLED)
String ProjectManager::_eligible_trash_path() const {
	const HashSet<String> &keys = project_list->get_selected_project_keys();
	if (keys.size() != 1) {
		return String();
	}
	const String path = *keys.begin();
	const String base = ProjectOperations::get_default_project_path();
	// Never offer this operation for missing registrations, links, network shares,
	// arbitrary imported trees or the default project folder itself.
	if (path.is_network_share_path() || path.simplify_path() != path || path.get_base_dir() != base || !path.get_file().is_valid_filename() || base.get_base_dir() == base) {
		return String();
	}
	Ref<DirAccess> fs = DirAccess::create(DirAccess::ACCESS_FILESYSTEM);
	if (fs->is_link(base) || fs->is_link(path) || !fs->file_exists(path.path_join("project.godot"))) {
		return String();
	}
	for (const ProjectList::Item &item : project_list->_projects) {
		if (item.path.to_lower().begins_with(path.to_lower() + "/")) {
			return String();
		}
	}
	return path;
}

void ProjectManager::_ask_trash_project() {
	trash_candidate = _eligible_trash_path();
	if (trash_candidate.is_empty()) {
		return;
	}
	trash_confirmation->clear();
	trash_confirmation->set_placeholder(trash_candidate.get_file());
	trash_dialog->set_text(vformat(TTR("This deletes the entire folder and all files inside it, including unrelated files.\nRecovery is not guaranteed.\n\n%s\n\nType the exact folder name to confirm: %s"), trash_candidate, trash_candidate.get_file()));
	trash_dialog->popup_centered();
	trash_confirmation->grab_focus();
}

void ProjectManager::_trash_project_confirmed() {
	const String target = trash_candidate;
	trash_candidate = String();
	String metadata_text;
	if (target.is_empty() || target != _eligible_trash_path() || trash_confirmation->get_text() != target.get_file() || ProjectOperations::validate_origin_folder(target, metadata_text) != OK) {
		_show_error(TTR("Project or confirmation did not match. Nothing was deleted."));
		return;
	}
	if (OS::get_singleton()->move_to_trash(target) != OK || DirAccess::dir_exists_absolute(target)) {
		_show_error(TTR("Could not move the folder to the trash. The project remains registered."));
		return;
	}
	project_list->erase_selected_projects(false);
	_update_project_buttons();
	_update_list_placeholder();
}
#endif
