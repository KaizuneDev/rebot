// Snapshot a Rebot joint in solver-independent, body-local frames. A changed
// configuration invalidates the space cache; no pointer to a deleted joint is retained.
#pragma once

#include "../joints/godot_cone_twist_joint_3d.h"
#include "../joints/godot_generic_6dof_joint_3d.h"
#include "../joints/godot_hinge_joint_3d.h"
#include "../joints/godot_pin_joint_3d.h"
#include "../joints/godot_slider_joint_3d.h"

#include <extensions/PxD6Joint.h>
#include <extensions/PxFixedJoint.h>
#include <extensions/PxPrismaticJoint.h>
#include <extensions/PxRevoluteJoint.h>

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
	float impulse = 0;
	bool cone = false;
	bool spring[3] = {};
	float stiffness[3] = {};
	float damping[3] = {};
	float force[3] = {};
	PxVec3 target{0.f};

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
					if (d6->get_flag(axis, PS3DE::G6DOF_JOINT_FLAG_ENABLE_ANGULAR_MOTOR) ||
							d6->get_flag(axis, PS3DE::G6DOF_JOINT_FLAG_ENABLE_LINEAR_MOTOR) ||
							d6->get_flag(axis, PS3DE::G6DOF_JOINT_FLAG_ENABLE_ANGULAR_SPRING)) {
						return false;
					}
					spring[i] = d6->get_flag(axis, PS3DE::G6DOF_JOINT_FLAG_ENABLE_LINEAR_SPRING);
					signature.push_back(spring[i]);
					if (spring[i]) {
						stiffness[i] = d6->get_param(axis, PS3DE::G6DOF_JOINT_LINEAR_SPRING_STIFFNESS);
						damping[i] = d6->get_param(axis, PS3DE::G6DOF_JOINT_LINEAR_SPRING_DAMPING);
						force[i] = d6->get_param(axis, PS3DE::G6DOF_JOINT_LINEAR_DRIVE_FORCE_LIMIT);
						target[i] = d6->get_param(axis, PS3DE::G6DOF_JOINT_LINEAR_SPRING_EQUILIBRIUM_POINT);
						if (!PxIsFinite(stiffness[i]) || !PxIsFinite(damping[i]) || !PxIsFinite(force[i]) || !PxIsFinite(target[i]) ||
								stiffness[i] < 0 || damping[i] < 0 || force[i] < 0) {
							return false;
						}
						signature.push_back(stiffness[i]);
						signature.push_back(damping[i]);
						signature.push_back(force[i]);
						signature.push_back(target[i]);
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
			if (i < 3 && spring[i]) {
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
		if (!target.isZero()) {
			joint->setDrivePosition(PxTransform(target));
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
