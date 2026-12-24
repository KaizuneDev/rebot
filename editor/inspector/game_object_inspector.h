/**************************************************************************/
/*  game_object_inspector.h                                               */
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

#pragma once

#include "core/object/callable_mp.h"
#include "editor/docks/scene_tree_dock.h"
#include "editor/editor_node.h"
#include "editor/editor_undo_redo_manager.h"
#include "editor/inspector/editor_inspector.h"
#include "scene/3d/game_object_3d.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/menu_button.h"
#include "scene/gui/popup_menu.h"

// Use the document selection, undo stack and real property editors. Never cache
// raw scene pointers in inspector controls that may outlive the selection.
class GameObjectInspector : public EditorInspectorPlugin {
	static constexpr const char *types[] = { "GameObject3D", "MeshInstance3D", "Camera3D", "OmniLight3D", "RigidBody3D", "StaticBody3D", "CharacterBody3D", "AnimationPlayer", "AudioStreamPlayer3D", "GPUParticles3D" };

	void select_item(ObjectID p_id) {
		Node *node = Object::cast_to<Node>(ObjectDB::get_instance(p_id));
		if (node && node->is_inside_tree()) {
			SceneTreeDock::get_singleton()->set_selected(node, true);
		}
	}

	void add_item(int p_index, ObjectID p_id) {
		ERR_FAIL_INDEX(p_index, int(sizeof(types) / sizeof(types[0])));
		auto *entity = Object::cast_to<GameObject3D>(ObjectDB::get_instance(p_id));
		Node *root = EditorNode::get_singleton()->get_edited_scene();
		if (!entity || !root || (entity != root && entity->get_owner() != root)) {
			return;
		}
		Node *child = Object::cast_to<Node>(ClassDB::instantiate(types[p_index]));
		ERR_FAIL_NULL(child);
		child->set_name(entity->prevalidate_child_name(child, types[p_index]));
		auto *history = EditorUndoRedoManager::get_singleton();
		history->create_action(p_index == 0 ? TTR("Create Child GameObject") : TTR("Add Component"), UndoRedo::MERGE_DISABLE, entity);
		history->add_do_method(entity, "add_child", child, true);
		history->add_do_method(child, "set_owner", root);
		history->add_do_reference(child);
		history->add_undo_method(entity, "remove_child", child);
		history->commit_action();
		select_item(child->get_instance_id());
	}

public:
	bool can_handle(Object *p_object) override {
		return Object::cast_to<GameObject3D>(p_object) != nullptr;
	}

	void parse_begin(Object *p_object) override {
		auto *entity = Object::cast_to<GameObject3D>(p_object);
		if (!entity) {
			return;
		}
		auto *panel = memnew(VBoxContainer);
		panel->set_name("RebotComponents");
		auto *menu = memnew(MenuButton);
		menu->set_name("AddComponent");
		menu->set_text(TTR("Add Component"));
		panel->add_child(menu);
		int index = 0;
		for (const char *type : types) {
			if (ClassDB::can_instantiate(type)) {
				menu->get_popup()->add_item(index == 0 ? TTR("Child GameObject") : String(type), index);
			}
			index++;
		}
		menu->get_popup()->connect("id_pressed", callable_mp(this, &GameObjectInspector::add_item).bind(entity->get_instance_id()));
		Node *root = EditorNode::get_singleton()->get_edited_scene();
		menu->set_disabled(!root || (entity != root && entity->get_owner() != root));
		for (int i = 0; i < entity->get_child_count(false); i++) {
			Node *child = entity->get_child(i, false);
			if (Object::cast_to<GameObject3D>(child) || (child->get_owner() != root && root != entity)) {
				continue;
			}
			auto *row = memnew(Button);
			row->set_text(String(child->get_name()) + "  /  " + child->get_class());
			row->set_clip_text(true);
			row->connect("pressed", callable_mp(this, &GameObjectInspector::select_item).bind(child->get_instance_id()));
			panel->add_child(row);
		}
		add_custom_control(panel);
	}
};
