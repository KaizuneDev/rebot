/**************************************************************************/
/*  joint_3d.h                                                            */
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

#include "scene/3d/node_3d.h"
#include "scene/3d/physics/physics_body_3d.h"

class Joint3D : public Node3D {
	GDCLASS(Joint3D, Node3D);

	RID ba, bb;

	RID joint;

	NodePath a;
	NodePath b;

	int solver_priority = 1;
	bool exclude_from_collision = true;
	String warning;
	bool configured = false;

	// Rebot: break limits (0 = unbreakable). PhysX enforces them inside its solver and uses
	// the registry to reach the node from a joint RID. For Jolt the node compares the load
	// of the last step with the limits. Main thread only.
	real_t break_force = 0;
	real_t break_torque = 0;
	bool broken = false;
	inline static HashMap<RID, Joint3D *> rebot_registry;

	void _update_break_check();
	void _check_break();

protected:
	void _disconnect_signals();
	void _body_exit_tree();
	void _update_joint(bool p_only_free = false);

	void _notification(int p_what);

	virtual void _configure_joint(RID p_joint, PhysicsBody3D *body_a, PhysicsBody3D *body_b) = 0;

	// Load carried during the last physics step, in newtons and newton meters.
	virtual float _get_break_load_force() const { return 0.0f; }
	virtual float _get_break_load_torque() const { return 0.0f; }

	static void _bind_methods();

	_FORCE_INLINE_ bool is_configured() const { return configured; }

public:
	virtual PackedStringArray get_configuration_warnings() const override;

	void set_node_a(const NodePath &p_node_a);
	NodePath get_node_a() const;

	void set_node_b(const NodePath &p_node_b);
	NodePath get_node_b() const;

	void set_solver_priority(int p_priority);
	int get_solver_priority() const;

	void set_exclude_nodes_from_collision(bool p_enable);
	bool get_exclude_nodes_from_collision() const;

	void set_break_force(real_t p_force);
	real_t get_break_force() const;
	void set_break_torque(real_t p_torque);
	real_t get_break_torque() const;
	bool is_broken() const { return broken; }
	void repair();
	// Set by a server that reports joint loads but does not enforce limits itself.
	// Switching a joint off has to keep its anchors, so that `repair()` can restore them.
	typedef void (*SetJointEnabled)(RID p_joint, bool p_enabled);
	inline static SetJointEnabled rebot_set_joint_enabled = nullptr;
	// Called by the physics server after a step; emits `broken` on the main loop.
	void rebot_mark_broken();
	static Joint3D *rebot_find(RID p_joint) {
		Joint3D **node = rebot_registry.getptr(p_joint);
		return node ? *node : nullptr;
	}

	RID get_rid() const { return joint; }
	Joint3D();
	~Joint3D();
};
