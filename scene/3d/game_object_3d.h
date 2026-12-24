#pragma once

#include "scene/3d/node_3d.h"

// Explicit entity boundary. Public direct children are components, except other
// entities. The scene tree remains the only owner of transforms and lifetime.
class GameObject3D : public Node3D {
	GDCLASS(GameObject3D, Node3D);

	StringName tag;
	uint32_t object_layer = 1;
	static void set_enabled_state(Node *p_target, bool p_enabled);
	bool owns_component(Node *p_component) const;

protected:
	static void _bind_methods();

public:
	void set_tag(const StringName &p_tag) { tag = p_tag; }
	StringName get_tag() const { return tag; }
	void set_object_layer(uint32_t p_mask) { object_layer = p_mask; }
	uint32_t get_object_layer() const { return object_layer; }
	void set_active(bool p_active) { set_enabled_state(this, p_active); }
	bool is_active() const { return get_process_mode() != PROCESS_MODE_DISABLED; }
	bool add_component(Node *p_component, bool p_persist = false);
	bool detach_component(Node *p_component);
	Node *get_component(const StringName &p_type) const;
	TypedArray<Node> get_components() const;
	bool is_component_enabled(Node *p_component) const;
	void set_component_enabled(Node *p_component, bool p_enabled);
};
