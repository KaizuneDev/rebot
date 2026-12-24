/**************************************************************************/
/*  physx_link_3d.h                                                       */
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

#include "core/config/engine.h"
#include "core/object/class_db.h"
#include "scene/3d/physics/physics_body_3d.h"

// Scene description only. SDK objects belong to the space and never escape to scripts.
class PhysXLink3D : public Node {
	GDCLASS(PhysXLink3D, Node);
	friend class RebotPhysXServer;

public:
	// Gear and rack couplings constrain two existing joints (PxGearJoint,
	// PxRackAndPinionJoint). Local X of each frame is the gear or rack axis.
	enum Mode {
		MODE_DISTANCE,
		MODE_FIXED,
		MODE_GEAR,
		MODE_RACK_AND_PINION,
	};

private:
	inline static SelfList<PhysXLink3D>::List live;
	inline static bool server_active = false;
	SelfList<PhysXLink3D> entry{ this };
	uint64_t revision = 0;
	bool broken = false;
	NodePath body_a;
	NodePath body_b;
	Transform3D frame_a;
	Transform3D frame_b;
	Mode mode = MODE_DISTANCE;
	NodePath joint_a;
	NodePath joint_b;
	float ratio = 1;
	bool collide_connected = false;
	float min_distance = 0;
	float max_distance = 1;
	float stiffness = 0;
	float damping = 0;
	float break_force = 0;
	float break_torque = 0;

protected:
	static void _bind_methods();

	void _notification(int p_what) {
		if (p_what == NOTIFICATION_ENTER_TREE && !Engine::get_singleton()->is_editor_hint()) {
			if (!server_active) {
				WARN_PRINT_ONCE("PhysXLink3D needs the PhysX 5 (Experimental) server. Link inactive.");
				return;
			}
			live.add(&entry);
		} else if (p_what == NOTIFICATION_EXIT_TREE) {
			entry.remove_from_list();
		}
	}

	void _validate_property(PropertyInfo &p_property) const {
		const bool distance = mode == MODE_DISTANCE;
		const bool coupling = mode == MODE_GEAR || mode == MODE_RACK_AND_PINION;
		const bool distance_only = p_property.name == "min_distance" || p_property.name == "max_distance" || p_property.name == "stiffness" || p_property.name == "damping";
		const bool coupling_only = p_property.name == "joint_a" || p_property.name == "joint_b" || p_property.name == "ratio";
		if ((distance_only && !distance) || (coupling_only && !coupling) || (p_property.name == "break_torque" && distance)) {
			p_property.usage &= ~PROPERTY_USAGE_EDITOR;
		}
	}

public:
	PackedStringArray get_configuration_warnings() const override {
		PackedStringArray warnings = Node::get_configuration_warnings();
		if (!server_active) {
			warnings.push_back("Select PhysX 5 (Experimental) and restart. Other servers cannot simulate this link.");
		}
		if (body_a.is_empty() || body_b.is_empty() || body_a == body_b) {
			warnings.push_back("Choose two distinct physics bodies in the same space, at least one dynamic.");
		}
		if (mode == MODE_DISTANCE && min_distance > max_distance) {
			warnings.push_back("Minimum distance exceeds maximum; link inactive.");
		}
		if (mode == MODE_GEAR || mode == MODE_RACK_AND_PINION) {
			if (ratio == 0) {
				warnings.push_back("A zero ratio couples nothing; link inactive.");
			}
			if (joint_a.is_empty() != joint_b.is_empty()) {
				warnings.push_back("Assign both joints (or neither): drift correction needs the hinge pair, or the hinge and the slider.");
			}
		}
		return warnings;
	}

	bool is_broken() const { return broken; }
	void repair() {
		broken = false;
		revision++;
	}
	NodePath get_body_a() const { return body_a; }
	void set_body_a(NodePath p_value) {
		if (body_a != p_value) {
			body_a = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
	NodePath get_body_b() const { return body_b; }
	void set_body_b(NodePath p_value) {
		if (body_b != p_value) {
			body_b = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
	Transform3D get_frame_a() const { return frame_a; }
	void set_frame_a(Transform3D p_value) {
		ERR_FAIL_COND(!p_value.is_finite() || !p_value.basis.is_rotation());
		if (frame_a != p_value) {
			frame_a = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
	Transform3D get_frame_b() const { return frame_b; }
	void set_frame_b(Transform3D p_value) {
		ERR_FAIL_COND(!p_value.is_finite() || !p_value.basis.is_rotation());
		if (frame_b != p_value) {
			frame_b = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
	Mode get_mode() const { return mode; }
	void set_mode(Mode p_value) {
		ERR_FAIL_INDEX(int(p_value), 4);
		if (mode != p_value) {
			mode = p_value;
			notify_property_list_changed();
			revision++;
			update_configuration_warnings();
		}
	}
	bool get_fixed() const { return mode == MODE_FIXED; }
	void set_fixed(bool p_value) {
		if (p_value) {
			set_mode(MODE_FIXED);
		} else if (mode == MODE_FIXED) {
			set_mode(MODE_DISTANCE);
		}
	}
	NodePath get_joint_a() const { return joint_a; }
	void set_joint_a(NodePath p_value) {
		if (joint_a != p_value) {
			joint_a = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
	NodePath get_joint_b() const { return joint_b; }
	void set_joint_b(NodePath p_value) {
		if (joint_b != p_value) {
			joint_b = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
	float get_ratio() const { return ratio; }
	void set_ratio(float p_value) {
		ERR_FAIL_COND(!Math::is_finite(p_value));
		if (ratio != p_value) {
			ratio = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
	bool get_collide_connected() const { return collide_connected; }
	void set_collide_connected(bool p_value) {
		if (collide_connected != p_value) {
			collide_connected = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
	float get_min_distance() const { return min_distance; }
	void set_min_distance(float p_value) {
		ERR_FAIL_COND(!Math::is_finite(p_value) || p_value < 0);
		if (min_distance != p_value) {
			min_distance = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
	float get_max_distance() const { return max_distance; }
	void set_max_distance(float p_value) {
		ERR_FAIL_COND(!Math::is_finite(p_value) || p_value < 0);
		if (max_distance != p_value) {
			max_distance = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
	float get_stiffness() const { return stiffness; }
	void set_stiffness(float p_value) {
		ERR_FAIL_COND(!Math::is_finite(p_value) || p_value < 0);
		if (stiffness != p_value) {
			stiffness = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
	float get_damping() const { return damping; }
	void set_damping(float p_value) {
		ERR_FAIL_COND(!Math::is_finite(p_value) || p_value < 0);
		if (damping != p_value) {
			damping = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
	float get_break_force() const { return break_force; }
	void set_break_force(float p_value) {
		ERR_FAIL_COND(!Math::is_finite(p_value) || p_value < 0);
		if (break_force != p_value) {
			break_force = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
	float get_break_torque() const { return break_torque; }
	void set_break_torque(float p_value) {
		ERR_FAIL_COND(!Math::is_finite(p_value) || p_value < 0);
		if (break_torque != p_value) {
			break_torque = p_value;
			revision++;
			update_configuration_warnings();
		}
	}
};

VARIANT_ENUM_CAST(PhysXLink3D::Mode);

// Enum constants need the Variant cast above, so the bindings live outside the class.
inline void PhysXLink3D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_body_a", "value"), &PhysXLink3D::set_body_a);
	ClassDB::bind_method(D_METHOD("get_body_a"), &PhysXLink3D::get_body_a);
	ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "body_a", PROPERTY_HINT_NODE_PATH_VALID_TYPES, "PhysicsBody3D"), "set_body_a", "get_body_a");
	ClassDB::bind_method(D_METHOD("set_body_b", "value"), &PhysXLink3D::set_body_b);
	ClassDB::bind_method(D_METHOD("get_body_b"), &PhysXLink3D::get_body_b);
	ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "body_b", PROPERTY_HINT_NODE_PATH_VALID_TYPES, "PhysicsBody3D"), "set_body_b", "get_body_b");
	ClassDB::bind_method(D_METHOD("set_frame_a", "value"), &PhysXLink3D::set_frame_a);
	ClassDB::bind_method(D_METHOD("get_frame_a"), &PhysXLink3D::get_frame_a);
	ADD_PROPERTY(PropertyInfo(Variant::TRANSFORM3D, "frame_a"), "set_frame_a", "get_frame_a");
	ClassDB::bind_method(D_METHOD("set_frame_b", "value"), &PhysXLink3D::set_frame_b);
	ClassDB::bind_method(D_METHOD("get_frame_b"), &PhysXLink3D::get_frame_b);
	ADD_PROPERTY(PropertyInfo(Variant::TRANSFORM3D, "frame_b"), "set_frame_b", "get_frame_b");
	ClassDB::bind_method(D_METHOD("set_mode", "value"), &PhysXLink3D::set_mode);
	ClassDB::bind_method(D_METHOD("get_mode"), &PhysXLink3D::get_mode);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "mode", PROPERTY_HINT_ENUM, "Distance,Fixed,Gear,Rack and Pinion"), "set_mode", "get_mode");
	ClassDB::bind_method(D_METHOD("set_fixed", "value"), &PhysXLink3D::set_fixed);
	ClassDB::bind_method(D_METHOD("get_fixed"), &PhysXLink3D::get_fixed);
	// Compatibility alias for scenes saved before `mode` existed: loadable, never stored twice.
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "fixed", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NONE), "set_fixed", "get_fixed");
	ClassDB::bind_method(D_METHOD("set_joint_a", "value"), &PhysXLink3D::set_joint_a);
	ClassDB::bind_method(D_METHOD("get_joint_a"), &PhysXLink3D::get_joint_a);
	ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "joint_a", PROPERTY_HINT_NODE_PATH_VALID_TYPES, "Joint3D"), "set_joint_a", "get_joint_a");
	ClassDB::bind_method(D_METHOD("set_joint_b", "value"), &PhysXLink3D::set_joint_b);
	ClassDB::bind_method(D_METHOD("get_joint_b"), &PhysXLink3D::get_joint_b);
	ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "joint_b", PROPERTY_HINT_NODE_PATH_VALID_TYPES, "Joint3D"), "set_joint_b", "get_joint_b");
	ClassDB::bind_method(D_METHOD("set_ratio", "value"), &PhysXLink3D::set_ratio);
	ClassDB::bind_method(D_METHOD("get_ratio"), &PhysXLink3D::get_ratio);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "ratio", PROPERTY_HINT_RANGE, "-1000,1000,0.0001,or_greater,or_less"), "set_ratio", "get_ratio");
	ClassDB::bind_method(D_METHOD("set_collide_connected", "value"), &PhysXLink3D::set_collide_connected);
	ClassDB::bind_method(D_METHOD("get_collide_connected"), &PhysXLink3D::get_collide_connected);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "collide_connected"), "set_collide_connected", "get_collide_connected");
	ClassDB::bind_method(D_METHOD("set_min_distance", "value"), &PhysXLink3D::set_min_distance);
	ClassDB::bind_method(D_METHOD("get_min_distance"), &PhysXLink3D::get_min_distance);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "min_distance", PROPERTY_HINT_RANGE, "0,10000,0.001,or_greater"), "set_min_distance", "get_min_distance");
	ClassDB::bind_method(D_METHOD("set_max_distance", "value"), &PhysXLink3D::set_max_distance);
	ClassDB::bind_method(D_METHOD("get_max_distance"), &PhysXLink3D::get_max_distance);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "max_distance", PROPERTY_HINT_RANGE, "0,10000,0.001,or_greater"), "set_max_distance", "get_max_distance");
	ClassDB::bind_method(D_METHOD("set_stiffness", "value"), &PhysXLink3D::set_stiffness);
	ClassDB::bind_method(D_METHOD("get_stiffness"), &PhysXLink3D::get_stiffness);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "stiffness", PROPERTY_HINT_RANGE, "0,10000,0.001,or_greater"), "set_stiffness", "get_stiffness");
	ClassDB::bind_method(D_METHOD("set_damping", "value"), &PhysXLink3D::set_damping);
	ClassDB::bind_method(D_METHOD("get_damping"), &PhysXLink3D::get_damping);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "damping", PROPERTY_HINT_RANGE, "0,10000,0.001,or_greater"), "set_damping", "get_damping");
	ClassDB::bind_method(D_METHOD("set_break_force", "value"), &PhysXLink3D::set_break_force);
	ClassDB::bind_method(D_METHOD("get_break_force"), &PhysXLink3D::get_break_force);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "break_force", PROPERTY_HINT_RANGE, "0,10000,0.001,or_greater"), "set_break_force", "get_break_force");
	ClassDB::bind_method(D_METHOD("set_break_torque", "value"), &PhysXLink3D::set_break_torque);
	ClassDB::bind_method(D_METHOD("get_break_torque"), &PhysXLink3D::get_break_torque);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "break_torque", PROPERTY_HINT_RANGE, "0,10000,0.001,or_greater"), "set_break_torque", "get_break_torque");
	ClassDB::bind_method(D_METHOD("is_broken"), &PhysXLink3D::is_broken);
	ClassDB::bind_method(D_METHOD("repair"), &PhysXLink3D::repair);
	ADD_SIGNAL(MethodInfo("broken"));
	BIND_ENUM_CONSTANT(MODE_DISTANCE);
	BIND_ENUM_CONSTANT(MODE_FIXED);
	BIND_ENUM_CONSTANT(MODE_GEAR);
	BIND_ENUM_CONSTANT(MODE_RACK_AND_PINION);
}
