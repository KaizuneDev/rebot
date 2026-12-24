/**************************************************************************/
/*  game_object_3d.cpp                                                    */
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

#include "game_object_3d.h"

#include "core/object/class_db.h"

bool GameObject3D::owns_component(Node *p_component) const {
	return p_component && p_component->get_parent() == this && !p_component->is_internal() &&
			!p_component->is_queued_for_deletion() && !Object::cast_to<GameObject3D>(p_component);
}

bool GameObject3D::add_component(Node *p_component, bool p_persist) {
	if (!p_component || p_component->get_parent() || p_component->is_inside_tree() || p_component->is_queued_for_deletion() ||
			Object::cast_to<GameObject3D>(p_component) || p_component->is_ancestor_of(this) || is_queued_for_deletion()) {
		return false;
	}
	// An enter-tree callback may remove itself. Resolve again before assigning ownership.
	const ObjectID id = p_component->get_instance_id();
	add_child(p_component, true);
	Node *child = Object::cast_to<Node>(ObjectDB::get_instance(id));
	if (!owns_component(child)) {
		return false;
	}
	if (p_persist) {
		child->set_owner(get_owner() ? get_owner() : this);
	}
	return true;
}

bool GameObject3D::detach_component(Node *p_component) {
	if (!owns_component(p_component)) {
		return false;
	}
	const ObjectID id = p_component->get_instance_id();
	remove_child(p_component);
	Node *child = Object::cast_to<Node>(ObjectDB::get_instance(id));
	return child && !child->get_parent(); // Caller now owns it.
}

Node *GameObject3D::get_component(const StringName &p_type) const {
	for (int i = 0; i < get_child_count(false); i++) {
		Node *child = get_child(i, false);
		if (owns_component(child) && child->is_class(p_type)) {
			return child;
		}
	}
	return nullptr;
}

TypedArray<Node> GameObject3D::get_components() const {
	TypedArray<Node> result;
	for (int i = 0; i < get_child_count(false); i++) {
		Node *child = get_child(i, false);
		if (owns_component(child)) {
			result.push_back(child);
		}
	}
	return result;
}

bool GameObject3D::is_component_enabled(Node *p_component) const {
	return owns_component(p_component) && p_component->get_process_mode() != PROCESS_MODE_DISABLED;
}

void GameObject3D::set_component_enabled(Node *p_component, bool p_enabled) {
	ERR_FAIL_COND(!owns_component(p_component));
	set_enabled_state(p_component, p_enabled);
}

void GameObject3D::set_enabled_state(Node *p_target, bool p_enabled) {
	if ((p_target->get_process_mode() != PROCESS_MODE_DISABLED) == p_enabled) {
		return;
	}
	// Preserve local state across serialization; never recursively overwrite child settings.
	Node3D *spatial = Object::cast_to<Node3D>(p_target);
	const StringName mode_key = SNAME("_rebot_resume_mode");
	const StringName shown_key = SNAME("_rebot_resume_visible");
	if (!p_enabled) {
		p_target->set_meta(mode_key, int(p_target->get_process_mode()));
		if (spatial) {
			p_target->set_meta(shown_key, spatial->is_visible());
			spatial->set_visible(false);
		}
		p_target->set_process_mode(PROCESS_MODE_DISABLED);
	} else {
		int mode = p_target->get_meta(mode_key, int(PROCESS_MODE_INHERIT));
		p_target->remove_meta(mode_key);
		if (spatial && p_target->has_meta(shown_key)) {
			bool visible = p_target->get_meta(shown_key);
			p_target->remove_meta(shown_key);
			spatial->set_visible(visible);
		}
		p_target->set_process_mode(mode >= 0 && mode < int(PROCESS_MODE_DISABLED) ? ProcessMode(mode) : PROCESS_MODE_INHERIT);
	}
}

void GameObject3D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_tag"), &GameObject3D::get_tag);
	ClassDB::bind_method(D_METHOD("set_tag", "tag"), &GameObject3D::set_tag);
	ClassDB::bind_method(D_METHOD("get_object_layer"), &GameObject3D::get_object_layer);
	ClassDB::bind_method(D_METHOD("set_object_layer", "mask"), &GameObject3D::set_object_layer);
	ClassDB::bind_method(D_METHOD("is_active"), &GameObject3D::is_active);
	ClassDB::bind_method(D_METHOD("set_active", "active"), &GameObject3D::set_active);
	ClassDB::bind_method(D_METHOD("add_component", "component", "persist"), &GameObject3D::add_component, DEFVAL(false));
	ClassDB::bind_method(D_METHOD("detach_component", "component"), &GameObject3D::detach_component);
	ClassDB::bind_method(D_METHOD("get_component", "type"), &GameObject3D::get_component);
	ClassDB::bind_method(D_METHOD("get_components"), &GameObject3D::get_components);
	ClassDB::bind_method(D_METHOD("is_component_enabled", "component"), &GameObject3D::is_component_enabled);
	ClassDB::bind_method(D_METHOD("set_component_enabled", "component", "enabled"), &GameObject3D::set_component_enabled);
	ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "tag"), "set_tag", "get_tag");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "object_layer", PROPERTY_HINT_FLAGS, "1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32"), "set_object_layer", "get_object_layer");
	// Process mode / visibility already serialize the state. Avoid a second conflicting field.
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "active", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_EDITOR), "set_active", "is_active");
}
