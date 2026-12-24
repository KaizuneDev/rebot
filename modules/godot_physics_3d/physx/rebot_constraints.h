/**************************************************************************/
/*  rebot_constraints.h                                                   */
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

// Snapshot a Rebot joint in solver-independent, body-local frames. A changed
// configuration invalidates the space cache; no pointer to a deleted joint is retained.

#include "../joints/godot_cone_twist_joint_3d.h"
#include "../joints/godot_generic_6dof_joint_3d.h"
#include "../joints/godot_hinge_joint_3d.h"
#include "../joints/godot_pin_joint_3d.h"
#include "../joints/godot_slider_joint_3d.h"

#include <PxPhysicsAPI.h>
#include <extensions/PxD6Joint.h>
#include <extensions/PxFixedJoint.h>
#include <extensions/PxPrismaticJoint.h>
#include <extensions/PxRevoluteJoint.h>
#include <extensions/PxSphericalJoint.h>

namespace {
using namespace physx;
struct RebotJoint {
	GodotJoint3D *source = nullptr;
	Transform3D a, b;
	// Zero means locked at origin, reversed limits mean free, ascending means limited.
	float low[6] = {};
	float high[6] = {};
	bool motor = false;
	float speed = 0;
	float break_force = 0;
	float break_torque = 0;
	float impulse = 0;
	bool cone = false;
	bool drive[6] = {};
	float stiffness[6] = {};
	float damping[6] = {};
	float force[6] = {};
	PxVec3 target[2] = { PxVec3(0.f), PxVec3(0.f) };
	PxVec3 velocity[2] = { PxVec3(0.f), PxVec3(0.f) };

	bool read_drive(GodotGeneric6DOFJoint3D *d6, Vector3::Axis axis, bool angular, Array &signature) {
		const int k = angular ? 1 : 0;
		const int index = 3 * k + int(axis);
		const bool sprung = d6->get_flag(axis, angular ? PS3DE::G6DOF_JOINT_FLAG_ENABLE_ANGULAR_SPRING : PS3DE::G6DOF_JOINT_FLAG_ENABLE_LINEAR_SPRING);
		const bool driven = d6->get_flag(axis, angular ? PS3DE::G6DOF_JOINT_FLAG_ENABLE_ANGULAR_MOTOR : PS3DE::G6DOF_JOINT_FLAG_ENABLE_LINEAR_MOTOR);
		drive[index] = sprung || driven;
		signature.push_back(drive[index]);
		if (!drive[index]) {
			return true;
		}
		if (sprung) {
			stiffness[index] = d6->get_param(axis, angular ? PS3DE::G6DOF_JOINT_ANGULAR_SPRING_STIFFNESS : PS3DE::G6DOF_JOINT_LINEAR_SPRING_STIFFNESS);
			damping[index] = d6->get_param(axis, angular ? PS3DE::G6DOF_JOINT_ANGULAR_SPRING_DAMPING : PS3DE::G6DOF_JOINT_LINEAR_SPRING_DAMPING);
			target[k][axis] = d6->get_param(axis, angular ? PS3DE::G6DOF_JOINT_ANGULAR_SPRING_EQUILIBRIUM_POINT : PS3DE::G6DOF_JOINT_LINEAR_SPRING_EQUILIBRIUM_POINT);
		}
		if (driven) {
			// Velocity servo: PhysX applies damping to the target velocity error.
			// Use a finite gain, bounded by the user drive force or torque.
			velocity[k][axis] = d6->get_param(axis, angular ? PS3DE::G6DOF_JOINT_ANGULAR_MOTOR_TARGET_VELOCITY : PS3DE::G6DOF_JOINT_LINEAR_MOTOR_TARGET_VELOCITY);
			damping[index] += 100.f;
		}
		force[index] = d6->get_param(axis, angular ? PS3DE::G6DOF_JOINT_ANGULAR_DRIVE_TORQUE_LIMIT : PS3DE::G6DOF_JOINT_LINEAR_DRIVE_FORCE_LIMIT);
		if (!PxIsFinite(stiffness[index]) || !PxIsFinite(damping[index]) || !PxIsFinite(force[index]) || !PxIsFinite(target[k][axis]) || !PxIsFinite(velocity[k][axis]) ||
				stiffness[index] < 0 || damping[index] < 0 || force[index] < 0) {
			return false;
		}
		signature.push_back(stiffness[index]);
		signature.push_back(damping[index]);
		signature.push_back(force[index]);
		signature.push_back(target[k][axis]);
		signature.push_back(velocity[k][axis]);
		return true;
	}

	void free_axis(int i) {
		low[i] = 1;
		high[i] = -1;
	}

	bool read(GodotJoint3D *joint, Array &signature) {
		source = joint;
		switch (joint->get_type()) {
			case PS3DE::JOINT_TYPE_PIN: {
				auto *pin = static_cast<GodotPinJoint3D *>(joint);
				a.origin = pin->get_position_a();
				b.origin = pin->get_position_b();
			} break;
			case PS3DE::JOINT_TYPE_HINGE: {
				auto *hinge = static_cast<GodotHingeJoint3D *>(joint);
				a = hinge->get_frame_a();
				b = hinge->get_frame_b();
				// The inherited hinge stores B with a reflected Z column. PhysX
				// requires two proper frames, with local X as the twist axis.
				b.basis.set_column(2, -b.basis.get_column(2));
				const Basis to_x(Vector3(0, 1, 0), -PxHalfPi);
				a.basis = a.basis * to_x;
				b.basis = b.basis * to_x;
				if (hinge->get_flag(PS3DE::HINGE_JOINT_FLAG_USE_LIMIT)) {
					low[3] = -hinge->get_param(PS3DE::HINGE_JOINT_LIMIT_UPPER);
					high[3] = -hinge->get_param(PS3DE::HINGE_JOINT_LIMIT_LOWER);
				} else {
					free_axis(3);
				}
				motor = hinge->get_flag(PS3DE::HINGE_JOINT_FLAG_ENABLE_MOTOR);
				speed = -hinge->get_param(PS3DE::HINGE_JOINT_MOTOR_TARGET_VELOCITY);
				impulse = hinge->get_param(PS3DE::HINGE_JOINT_MOTOR_MAX_IMPULSE);
			} break;
			case PS3DE::JOINT_TYPE_SLIDER: {
				auto *slider = static_cast<GodotSliderJoint3D *>(joint);
				a = slider->getFrameOffsetA();
				b = slider->getFrameOffsetB();
				low[0] = slider->get_param(PS3DE::SLIDER_JOINT_LINEAR_LIMIT_LOWER);
				high[0] = slider->get_param(PS3DE::SLIDER_JOINT_LINEAR_LIMIT_UPPER);
				low[3] = slider->get_param(PS3DE::SLIDER_JOINT_ANGULAR_LIMIT_LOWER);
				high[3] = slider->get_param(PS3DE::SLIDER_JOINT_ANGULAR_LIMIT_UPPER);
			} break;
			case PS3DE::JOINT_TYPE_CONE_TWIST: {
				auto *twist = static_cast<GodotConeTwistJoint3D *>(joint);
				a = twist->get_frame_a();
				b = twist->get_frame_b();
				cone = true;
				high[3] = twist->get_param(PS3DE::CONE_TWIST_JOINT_TWIST_SPAN);
				high[4] = high[5] = twist->get_param(PS3DE::CONE_TWIST_JOINT_SWING_SPAN);
				for (int i = 3; i < 6; ++i) {
					low[i] = -high[i];
					if (high[i] >= PxPi) {
						free_axis(i);
					}
				}
			} break;
			case PS3DE::JOINT_TYPE_6DOF: {
				auto *d6 = static_cast<GodotGeneric6DOFJoint3D *>(joint);
				a = d6->getFrameOffsetA();
				b = d6->getFrameOffsetB();
				for (int i = 0; i < 3; ++i) {
					const auto axis = Vector3::Axis(i);
					if (!read_drive(d6, axis, false, signature) || !read_drive(d6, axis, true, signature)) {
						return false;
					}
					if (d6->get_flag(axis, PS3DE::G6DOF_JOINT_FLAG_ENABLE_LINEAR_LIMIT)) {
						low[i] = d6->get_param(axis, PS3DE::G6DOF_JOINT_LINEAR_LOWER_LIMIT);
						high[i] = d6->get_param(axis, PS3DE::G6DOF_JOINT_LINEAR_UPPER_LIMIT);
					} else {
						free_axis(i);
					}
					if (d6->get_flag(axis, PS3DE::G6DOF_JOINT_FLAG_ENABLE_ANGULAR_LIMIT)) {
						low[i + 3] = d6->get_param(axis, PS3DE::G6DOF_JOINT_ANGULAR_LOWER_LIMIT);
						high[i + 3] = d6->get_param(axis, PS3DE::G6DOF_JOINT_ANGULAR_UPPER_LIMIT);
					} else {
						free_axis(i + 3);
					}
				}
			} break;
			default:
				return false;
		}
		if (!a.is_finite() || !b.is_finite() || !a.basis.is_rotation() || !b.basis.is_rotation() || !Math::is_finite(speed) || !Math::is_finite(impulse) || impulse < 0) {
			return false;
		}
		signature.push_back(joint->get_self());
		signature.push_back(int(joint->get_type()));
		signature.push_back(joint->get_body_ptr()[0]->get_self());
		signature.push_back(joint->get_body_ptr()[1]->get_self());
		signature.push_back(joint->is_disabled_collisions_between_bodies());
		signature.push_back(a);
		signature.push_back(b);
		signature.push_back(motor);
		signature.push_back(speed);
		signature.push_back(impulse);
		for (int i = 0; i < 6; ++i) {
			if (!Math::is_finite(low[i]) || !Math::is_finite(high[i]) || (low[i] == high[i] && low[i] != 0)) {
				return false;
			}
			if (i >= 3 && low[i] < high[i] && (low[i] <= -PxPi || high[i] >= PxPi)) {
				return false;
			}
			signature.push_back(low[i]);
			signature.push_back(high[i]);
		}
		return true;
	}

	PxJoint *create(PxPhysics &sdk, PxRigidActor *first, PxRigidActor *second, PxTransform local_a, PxTransform local_b) const {
		if (source->get_type() == PS3DE::JOINT_TYPE_PIN) {
			return PxSphericalJointCreate(sdk, first, local_a, second, local_b);
		}
		bool fixed = true;
		for (int i = 0; i < 6; ++i) {
			fixed = fixed && low[i] == high[i];
		}
		if (fixed) {
			return PxFixedJointCreate(sdk, first, local_a, second, local_b);
		}
		if (source->get_type() == PS3DE::JOINT_TYPE_HINGE) {
			auto *joint = PxRevoluteJointCreate(sdk, first, local_a, second, local_b);
			if (joint && low[3] < high[3]) {
				joint->setLimit(PxJointAngularLimitPair(low[3], high[3]));
				joint->setRevoluteJointFlag(PxRevoluteJointFlag::eLIMIT_ENABLED, true);
			}
			if (joint && motor) {
				joint->setDriveVelocity(speed);
				joint->setDriveForceLimit(impulse);
				joint->setRevoluteJointFlag(PxRevoluteJointFlag::eDRIVE_ENABLED, true);
			}
			return joint;
		}
		if (source->get_type() == PS3DE::JOINT_TYPE_SLIDER && low[3] == high[3]) {
			auto *joint = PxPrismaticJointCreate(sdk, first, local_a, second, local_b);
			if (joint && low[0] < high[0]) {
				joint->setLimit(PxJointLinearLimitPair(sdk.getTolerancesScale(), low[0], high[0]));
				joint->setPrismaticJointFlag(PxPrismaticJointFlag::eLIMIT_ENABLED, true);
			}
			return joint;
		}
		auto *joint = PxD6JointCreate(sdk, first, local_a, second, local_b);
		if (!joint) {
			return nullptr;
		}
		for (int i = 0; i < 6; ++i) {
			const auto axis = PxD6Axis::Enum(i);
			if (drive[i] && low[i] != high[i]) {
				joint->setDrive(PxD6Drive::Enum(i), PxD6JointDrive(stiffness[i], damping[i], force[i], false));
			}
			if (low[i] > high[i]) {
				joint->setMotion(axis, PxD6Motion::eFREE);
			} else if (low[i] < high[i]) {
				joint->setMotion(axis, PxD6Motion::eLIMITED);
				if (i < 3) {
					joint->setLinearLimit(axis, PxJointLinearLimitPair(sdk.getTolerancesScale(), low[i], high[i]));
				}
			}
		}
		if (!target[0].isZero() || !target[1].isZero()) {
			const PxVec3 &r = target[1];
			const PxQuat orientation = PxQuat(r.x, PxVec3(1, 0, 0)) * PxQuat(r.y, PxVec3(0, 1, 0)) * PxQuat(r.z, PxVec3(0, 0, 1));
			joint->setDrivePosition(PxTransform(target[0], orientation));
		}
		if (!velocity[0].isZero() || !velocity[1].isZero()) {
			// SDK twist/swing drive uses the opposite angular velocity sign
			// from positive B-relative-to-A rotation in the scene API.
			joint->setDriveVelocity(velocity[0], -velocity[1]);
		}
		if (low[3] < high[3]) {
			joint->setTwistLimit(PxJointAngularLimitPair(low[3], high[3]));
		}
		if (cone && low[4] < high[4]) {
			joint->setSwingLimit(PxJointLimitCone(high[4], high[5]));
		} else if (low[4] < high[4] || low[5] < high[5]) {
			joint->setPyramidSwingLimit(PxJointLimitPyramid(low[4] < high[4] ? low[4] : -1.f, low[4] < high[4] ? high[4] : 1.f,
					low[5] < high[5] ? low[5] : -1.f, low[5] < high[5] ? high[5] : 1.f));
		}
		return joint;
	}
};
} // namespace
