/**************************************************************************/
/*  rebot_physx.cpp                                                       */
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

// Rebot experimental CPU solver. The existing 3D server owns RIDs, areas,
// query acceleration, node callbacks and force integration. PhysX owns the
// rigid constraint solve and pose integration, never an additional second step.
#include "../godot_physics_server_3d.h"
#include "physx_link_3d.h"
#include "physx_simulation.h"
#include "rebot_constraints.h"

#include "core/config/project_settings.h"
#include "core/debugger/engine_debugger.h"
#include "core/os/os.h"
#include "scene/3d/physics/joints/joint_3d.h"
#include "servers/physics_3d/physics_server_3d_wrap_mt.h"

#include <PxPhysicsAPI.h>
#include <cooking/PxCooking.h>
#include <extensions/PxDefaultCpuDispatcher.h>
#include <extensions/PxGearJoint.h>
#include <extensions/PxRackAndPinionJoint.h>
#include <extensions/PxRigidBodyExt.h>
#include <extensions/PxSphericalJoint.h>

void register_physx_links() {
	GDREGISTER_CLASS(PhysXLink3D);
	GDREGISTER_ABSTRACT_CLASS(PhysXSimulation);
}

namespace {
using namespace physx;
static_assert(PX_PHYSICS_VERSION_MAJOR == 5 && PX_PHYSICS_VERSION_MINOR == 7);

PxVec3 px(const Vector3 &v) {
	return PxVec3(v.x, v.y, v.z);
}
Vector3 gd(const PxVec3 &v) {
	return Vector3(v.x, v.y, v.z);
}
PxTransform px(const Transform3D &x) {
	Quaternion q = x.basis.get_rotation_quaternion();
	return PxTransform(px(x.origin), PxQuat(q.x, q.y, q.z, q.w));
}
Transform3D gd(const PxTransform &x) {
	return Transform3D(Basis(Quaternion(x.q.x, x.q.y, x.q.z, x.q.w)), gd(x.p));
}

PxFilterFlags filter(PxFilterObjectAttributes, PxFilterData a, PxFilterObjectAttributes, PxFilterData b,
		PxPairFlags &flags, const void *, PxU32) {
	if (!(a.word0 & b.word1) && !(b.word0 & a.word1)) {
		return PxFilterFlag::eSUPPRESS;
	}
	flags = PxPairFlag::eCONTACT_DEFAULT |
			PxPairFlag::eNOTIFY_TOUCH_FOUND | PxPairFlag::eNOTIFY_TOUCH_PERSISTS |
			PxPairFlag::eNOTIFY_CONTACT_POINTS;
	return (a.word2 || b.word2) ? PxFilterFlag::eCALLBACK : PxFilterFlag::eDEFAULT;
}

struct World final : PxSimulationEventCallback, PxSimulationFilterCallback {
	// A snapshot of the exception list is stable while the server is locked.
	// Only pairs involving a body with exceptions pay for this callback.
	PxFilterFlags pairFound(PxU64, PxFilterObjectAttributes, PxFilterData, const PxActor *a, const PxShape *,
			PxFilterObjectAttributes, PxFilterData, const PxActor *b, const PxShape *, PxPairFlags &) override {
		const auto *first = static_cast<const GodotBody3D *>(a->userData);
		const auto *second = static_cast<const GodotBody3D *>(b->userData);
		if (first->has_exception(second->get_self()) || second->has_exception(first->get_self())) {
			return PxFilterFlag::eSUPPRESS;
		}
		return PxFilterFlag::eDEFAULT;
	}

	void pairLost(PxU64, PxFilterObjectAttributes, PxFilterData, PxFilterObjectAttributes, PxFilterData, bool) override {}
	bool statusChange(PxU64 &, PxPairFlags &, PxFilterFlags &) override { return false; }

	PxScene *scene = nullptr;
	HashMap<GodotBody3D *, PxRigidActor *> actors;
	LocalVector<PxJoint *> joints;
	HashMap<GodotJoint3D *, PxJoint *> native_joints; // Scene joints, for gear and rack drift correction.
	HashMap<PxJoint *, ObjectID> links;
	HashMap<PxJoint *, RID> breakable; // Scene joints with break limits, by joint RID.
	Array topology;
	bool sampling = false;
	Array samples;
	uint64_t contacts = 0;
	uint64_t steps = 0;
	uint64_t cooked = 0;

	~World() {
		for (PxJoint *j : joints) {
			j->release();
		}
		for (const auto &entry : actors) {
			entry.value->release();
		}
		if (scene) {
			scene->release();
		}
	}

	void onContact(const PxContactPairHeader &header, const PxContactPair *pairs, PxU32 count) override {
		// fetchResults delivers this callback synchronously under the space lock.
		if (header.flags & (PxContactPairHeaderFlag::eREMOVED_ACTOR_0 | PxContactPairHeaderFlag::eREMOVED_ACTOR_1)) {
			return;
		}
		for (PxU32 i = 0; i < count; ++i) {
			const PxContactPair &pair = pairs[i];
			if (pair.flags & (PxContactPairFlag::eREMOVED_SHAPE_0 | PxContactPairFlag::eREMOVED_SHAPE_1)) {
				continue;
			}
			PxContactPairPoint points[32];
			const PxU32 size = pair.extractContacts(points, 32);
			contacts += size;
			if (sampling) {
				for (PxU32 n = 0; n < size && samples.size() < 128; n++) {
					samples.push_back(Array{ gd(points[n].position), gd(points[n].normal) });
				}
			}
			auto *body = static_cast<GodotBody3D *>(header.actors[0]->userData);
			GodotSpace3D *space = body->get_space();
			if (space->is_debugging_contacts()) {
				for (PxU32 n = 0; n < size; ++n) {
					if (points[n].position.isFinite()) {
						space->add_debug_contact(gd(points[n].position));
					}
				}
			}
			for (int side = 0; side < 2; ++side) {
				auto *a = static_cast<GodotBody3D *>(header.actors[side]->userData);
				auto *b = static_cast<GodotBody3D *>(header.actors[1 - side]->userData);
				if (!a->can_report_contacts()) {
					continue;
				}
				for (PxU32 n = 0; n < size; ++n) {
					if (!points[n].position.isFinite() || !points[n].normal.isFinite() || !points[n].impulse.isFinite()) {
						continue;
					}
					const Vector3 p = gd(points[n].position);
					const real_t sign = side == 0 ? 1 : -1;
					a->add_contact(p, gd(points[n].normal) * sign, MAX(0.0f, -points[n].separation),
							int(uintptr_t(pair.shapes[side]->userData)), a->get_velocity_in_local_point(p - a->get_transform().origin),
							p, int(uintptr_t(pair.shapes[1 - side]->userData)), b->get_instance_id(), b->get_self(),
							b->get_velocity_in_local_point(p - b->get_transform().origin), gd(points[n].impulse) * sign);
				}
			}
		}
	}
	void onConstraintBreak(PxConstraintInfo *, PxU32) override {}
	void onWake(PxActor **, PxU32) override {}
	void onSleep(PxActor **, PxU32) override {}
	void onTrigger(PxTriggerPair *, PxU32) override {} // Areas are evaluated by the native server.
	void onAdvance(const PxRigidBody *const *, const PxTransform *, PxU32) override {}
};

PxShape *create_shape(PxPhysics &sdk, GodotShape3D *shape, PxMaterial &material, PxTransform &local) {
	switch (shape->get_type()) {
		case PS3DE::SHAPE_BOX:
			return sdk.createShape(PxBoxGeometry(px(static_cast<GodotBoxShape3D *>(shape)->get_half_extents())), material, true);
		case PS3DE::SHAPE_SPHERE:
			return sdk.createShape(PxSphereGeometry(float(shape->get_data())), material, true);
		case PS3DE::SHAPE_CAPSULE: {
			auto *cap = static_cast<GodotCapsuleShape3D *>(shape);
			local.q = local.q * PxQuat(PxHalfPi, PxVec3(0, 0, 1));
			const float half = cap->get_height() * 0.5f - cap->get_radius();
			if (half <= 0) {
				return sdk.createShape(PxSphereGeometry(cap->get_radius()), material, true);
			}
			return sdk.createShape(PxCapsuleGeometry(cap->get_radius(), half), material, true);
		}
		case PS3DE::SHAPE_CONVEX_POLYGON:
		case PS3DE::SHAPE_CONCAVE_POLYGON: {
			const bool convex = shape->get_type() == PS3DE::SHAPE_CONVEX_POLYGON;
			PackedVector3Array vertices;
			if (convex) {
				vertices = shape->get_data();
			} else {
				Dictionary data = shape->get_data();
				vertices = data["faces"];
			}
			LocalVector<PxVec3> points;
			for (const Vector3 &v : vertices) {
				points.push_back(px(v));
			}
			PxCookingParams params(sdk.getTolerancesScale());
			PxBoundedData input;
			input.count = points.size();
			input.stride = sizeof(PxVec3);
			input.data = points.ptr();
			if (convex) {
				PxConvexMeshDesc desc;
				desc.points = input;
				desc.flags = PxConvexFlag::eCOMPUTE_CONVEX;
				PxConvexMesh *mesh = PxCreateConvexMesh(params, desc, sdk.getPhysicsInsertionCallback());
				if (!mesh) {
					return nullptr;
				}
				PxShape *result = sdk.createShape(PxConvexMeshGeometry(mesh), material, true);
				mesh->release();
				return result;
			}
			PxTriangleMeshDesc desc;
			desc.points = input;
			desc.flags = PxMeshFlag::eFLIPNORMALS;
			PxTriangleMesh *mesh = PxCreateTriangleMesh(params, desc, sdk.getPhysicsInsertionCallback());
			if (!mesh) {
				return nullptr;
			}
			PxShape *result = sdk.createShape(PxTriangleMeshGeometry(mesh), material, true);
			mesh->release();
			return result;
		}
		default:
			return nullptr;
	}
}
} // namespace

using namespace physx;
class RebotPhysXServer final : public GodotPhysicsServer3D {
	PxDefaultAllocator allocator;
	PxDefaultErrorCallback errors;
	PxFoundation *foundation = nullptr;
	PxPhysics *sdk = nullptr;
	PxDefaultCpuDispatcher *dispatcher = nullptr;
	HashMap<GodotSpace3D *, World *> worlds;
	bool trace = false;
	bool stream_frames = false;

#ifdef DEBUG_ENABLED
	// Editor dock -> "rebot_physx:control" [command, value]. Runs on the main thread between steps.
	static Error capture(void *, const String &p_msg, const Array &p_args, bool &r_captured) {
		r_captured = p_msg == "control" && p_args.size() == 2 && p_args[0].get_type() == Variant::STRING;
		if (!r_captured) {
			return OK;
		}
		const String command = p_args[0];
		if (command == "pause") {
			PhysXSimulation::set_paused(true);
		} else if (command == "resume") {
			PhysXSimulation::set_paused(false);
		} else if (command == "step") {
			PhysXSimulation::step(CLAMP(int(p_args[1]), 1, 1000));
		} else if (command == "speed") {
			PhysXSimulation::set_speed(CLAMP(float(p_args[1]), 0.01f, 100.0f));
		} else if (command == "reset") {
			PhysXSimulation::reset_controls();
		} else {
			r_captured = false;
		}
		return OK;
	}
#endif

	void retire(GodotSpace3D *space) {
		World **slot = worlds.getptr(space);
		if (slot) {
			World *world = *slot;
			if (trace) {
				print_line(vformat("REBOT_PHYSX actors=%d steps=%d contacts=%d joints=%d cooked=%d", world->actors.size(), world->steps, world->contacts, world->joints.size(), world->cooked));
			}
			memdelete(world);
			worlds.erase(space);
		}
	}

	bool add_actor(World &world, GodotBody3D *b) {
		const auto mode = b->get_mode();
		const bool fixed = mode == PS3DE::BODY_MODE_STATIC;
		const PxTransform pose = px(b->get_transform());
		PxRigidDynamic *moving = fixed ? nullptr : sdk->createRigidDynamic(pose);
		PxRigidActor *actor = fixed ? static_cast<PxRigidActor *>(sdk->createRigidStatic(pose)) : moving;
		if (!actor) {
			return false;
		}
		world.actors.insert(b, actor);
		actor->userData = b;
		const float friction = Math::abs(b->get_friction());
		PxMaterial *material = sdk->createMaterial(friction, friction, CLAMP(float(b->get_bounce()), 0.f, 1.f));
		if (!material) {
			return false;
		}
		material->setFrictionCombineMode(PxCombineMode::eMIN);
		for (int i = 0; i < b->get_shape_count(); ++i) {
			if (b->is_shape_disabled(i)) {
				continue;
			}
			PxTransform local = px(b->get_shape_transform(i));
			GodotShape3D *geometry = b->get_shape(i);
			PxShape *shape = create_shape(*sdk, geometry, *material, local);
			if (!shape) {
				material->release();
				return false;
			}
			if (geometry->get_type() == PS3DE::SHAPE_CONVEX_POLYGON || geometry->get_type() == PS3DE::SHAPE_CONCAVE_POLYGON) {
				world.cooked++;
			}
			shape->userData = reinterpret_cast<void *>(uintptr_t(i));
			shape->setLocalPose(local);
			shape->setSimulationFilterData(PxFilterData(b->get_collision_layer(), b->get_collision_mask(), b->get_exceptions().size(), 0));
			const bool attached = actor->attachShape(*shape);
			shape->release();
			if (!attached) {
				material->release();
				return false;
			}
		}
		material->release();
		if (moving) {
			if (mode == PS3DE::BODY_MODE_KINEMATIC) {
				moving->setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC, true);
			} else {
				if (mode == PS3DE::BODY_MODE_RIGID) {
					// Use the same inertia eigensystem as Rebot's torque integrator.
					const Vector3 inertia = b->get_inv_inertia().inverse();
					if (!inertia.is_finite() || !Math::is_finite(b->mass) || b->mass <= 0) {
						return false;
					}
					moving->setMass(b->mass);
					moving->setCMassLocalPose(px(Transform3D(b->principal_inertia_axes_local, b->get_center_of_mass_local())));
					moving->setMassSpaceInertiaTensor(px(inertia));
					if (trace) {
						print_line(vformat("REBOT_MASS m=%s center=%s moments=%s", moving->getMass(), gd(moving->getCMassLocalPose().p), gd(moving->getMassSpaceInertiaTensor())));
					}
				} else if (!PxRigidBodyExt::setMassAndUpdateInertia(*moving, b->mass)) {
					return false;
				}
				moving->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_SPECULATIVE_CCD, b->is_continuous_collision_detection_enabled());
				moving->setLinearDamping(0);
				moving->setAngularDamping(0);
				moving->setSolverIterationCounts(CLAMP(b->get_space()->get_solver_iterations(), 1, 255));
				for (int i = 0; i < 6; ++i) {
					const bool lock = (i >= 3 && mode == PS3DE::BODY_MODE_RIGID_LINEAR) || b->is_axis_locked(PS3DE::BodyAxis(1 << i));
					moving->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::Enum(1 << i), lock);
				}
			}
		}
		world.scene->addActor(*actor);
		return true;
	}

	World *prepare(GodotSpace3D *space) {
		if (!sdk || !dispatcher) {
			WARN_PRINT_ONCE("PhysX CPU initialization failed. Check foundation, dispatcher and SDK availability.");
			return nullptr;
		}
		Array signature;
		HashSet<GodotJoint3D *> joints;
		LocalVector<RebotJoint> plans;
		signature.push_back(space->get_solver_iterations());
		for (GodotCollisionObject3D *obj : space->get_objects()) {
			if (obj->get_type() == GodotCollisionObject3D::TYPE_AREA) {
				continue;
			}
			if (obj->get_type() != GodotCollisionObject3D::TYPE_BODY || !obj->get_transform().is_finite() || !obj->get_transform().basis.is_rotation()) {
				WARN_PRINT_ONCE("PhysX requires rigid body transforms without scale and does not support soft bodies here.");
				return nullptr;
			}
			auto *b = static_cast<GodotBody3D *>(obj);
			signature.push_back(b->get_self());
			signature.push_back(int(b->get_mode()));
			signature.push_back(b->mass);
			if (b->get_mode() == PS3DE::BODY_MODE_RIGID) {
				const Vector3 inv = b->get_inv_inertia();
				if (!inv.is_finite() || inv[inv.min_axis_index()] <= 0 || !b->get_center_of_mass_local().is_finite() || !b->principal_inertia_axes_local.is_rotation()) {
					WARN_PRINT_ONCE("Invalid PhysX mass frame: check inertia, center of mass and enabled shapes.");
					return nullptr;
				}
				signature.push_back(inv);
				signature.push_back(b->principal_inertia_axes_local);
				signature.push_back(b->get_center_of_mass_local());
			}
			const VSet<RID> &exceptions = b->get_exceptions();
			signature.push_back(exceptions.size());
			for (int i = 0; i < exceptions.size(); i++) {
				signature.push_back(exceptions[i]);
			}
			signature.push_back(b->get_friction());
			signature.push_back(b->get_bounce());
			signature.push_back(b->get_collision_layer());
			signature.push_back(b->get_collision_mask());
			signature.push_back(b->is_continuous_collision_detection_enabled());
			for (int axis = 0; axis < 6; ++axis) {
				signature.push_back(b->is_axis_locked(PS3DE::BodyAxis(1 << axis)));
			}
			for (int i = 0; i < b->get_shape_count(); ++i) {
				if (b->is_shape_disabled(i)) {
					continue;
				}
				auto *shape = b->get_shape(i);
				const auto kind = shape->get_type();
				if (!b->get_shape_transform(i).basis.is_rotation() || (kind != PS3DE::SHAPE_BOX && kind != PS3DE::SHAPE_SPHERE && kind != PS3DE::SHAPE_CAPSULE && kind != PS3DE::SHAPE_CONVEX_POLYGON && !(kind == PS3DE::SHAPE_CONCAVE_POLYGON && b->get_mode() == PS3DE::BODY_MODE_STATIC))) {
					WARN_PRINT_ONCE(vformat("Unsupported PhysX collider type or transform (shape %d, type %d); use unscaled primitives, convex hulls or static triangle meshes.", i, int(kind)));
					return nullptr;
				}
				signature.push_back(i);
				signature.push_back(shape->get_self());
				signature.push_back(b->get_shape_transform(i));
				signature.push_back(shape->get_data());
			}
			for (const auto &entry : b->get_constraint_map()) {
				GodotJoint3D *joint = joint_owner.get_or_null(entry.key->get_self());
				if (!joint) {
					continue;
				}
				joints.insert(joint);
			}
		}
		for (auto *joint : joints) {
			// Break limits live on the scene node; a broken joint stays out until repaired.
			const Joint3D *node = Joint3D::rebot_find(joint->get_self());
			if (node && node->is_broken()) {
				continue;
			}
			RebotJoint plan;
			if (!plan.read(joint, signature)) {
				WARN_PRINT_ONCE("Unsupported PhysX joint configuration: using the native compatibility solver for the entire space.");
				return nullptr;
			}
			if (node) {
				plan.break_force = node->get_break_force();
				plan.break_torque = node->get_break_torque();
				signature.push_back(plan.break_force);
				signature.push_back(plan.break_torque);
			}
			plans.push_back(plan);
		}
		struct LinkPlan {
			PhysXLink3D *link;
			GodotBody3D *a;
			GodotBody3D *b;
			GodotJoint3D *coupled[2] = {};
		};
		LocalVector<LinkPlan> links;
		// This server runs on the main thread. Resolve scene paths here, never on SDK workers.
		for (auto *it = PhysXLink3D::live.first(); it; it = it->next()) {
			auto *link = it->self();
			if (link->broken) {
				continue;
			}
			auto *first = Object::cast_to<PhysicsBody3D>(link->get_node_or_null(link->body_a));
			auto *second = Object::cast_to<PhysicsBody3D>(link->get_node_or_null(link->body_b));
			if (!first || !second || first == second) {
				WARN_PRINT_ONCE("PhysXLink3D inactive: two distinct PhysicsBody3D paths required.");
				continue;
			}
			auto *a = body_owner.get_or_null(first->get_rid());
			auto *b = body_owner.get_or_null(second->get_rid());
			if (!a || !b || a->get_space() != space) {
				continue;
			}
			if (b->get_space() != space || (a->get_mode() <= PS3DE::BODY_MODE_KINEMATIC && b->get_mode() <= PS3DE::BODY_MODE_KINEMATIC) || (link->mode == PhysXLink3D::MODE_DISTANCE && link->min_distance > link->max_distance)) {
				WARN_PRINT_ONCE("PhysXLink3D inactive: check shared space, dynamic endpoint and distance interval.");
				continue;
			}
			LinkPlan plan{ link, a, b };
			const bool coupling = link->mode == PhysXLink3D::MODE_GEAR || link->mode == PhysXLink3D::MODE_RACK_AND_PINION;
			if (coupling) {
				// The SDK corrects drift from the scene joints' measured angle and travel. Each must
				// be the matching native joint type and attach to one of the coupled bodies.
				const NodePath *paths[2] = { &link->joint_a, &link->joint_b };
				bool usable = link->ratio != 0 && Math::is_finite(link->ratio) && link->joint_a.is_empty() == link->joint_b.is_empty();
				for (int side = 0; usable && side < 2; ++side) {
					if (paths[side]->is_empty()) {
						continue;
					}
					auto *node = Object::cast_to<Joint3D>(link->get_node_or_null(*paths[side]));
					GodotJoint3D *native = node ? joint_owner.get_or_null(node->get_rid()) : nullptr;
					const auto wanted = side == 1 && link->mode == PhysXLink3D::MODE_RACK_AND_PINION ? PS3DE::JOINT_TYPE_SLIDER : PS3DE::JOINT_TYPE_HINGE;
					const GodotBody3D *endpoint = side == 0 ? a : b;
					usable = native && native->get_type() == wanted && (native->get_body_ptr()[0] == endpoint || native->get_body_ptr()[1] == endpoint);
					plan.coupled[side] = native;
				}
				if (!usable) {
					WARN_PRINT_ONCE("PhysXLink3D inactive: gear and rack couplings need a nonzero ratio and either no joints or joint_a as the HingeJoint3D of body_a plus joint_b as the HingeJoint3D (gear) or SliderJoint3D (rack) of body_b.");
					continue;
				}
			}
			links.push_back(plan);
			signature.push_back(link->get_instance_id());
			signature.push_back(link->revision);
			signature.push_back(a->get_self());
			signature.push_back(b->get_self());
			for (const GodotJoint3D *native : plan.coupled) {
				signature.push_back(native ? native->get_self() : RID());
			}
		}
		if (worlds.has(space)) {
			if (worlds[space]->topology == signature) {
				return worlds[space];
			}
			retire(space);
		}
		World *world = memnew(World);
		worlds.insert(space, world);
		world->topology = signature;
		PxSceneDesc desc(sdk->getTolerancesScale());
		desc.gravity = PxVec3(0); // Rebot integrates forces, area overrides and damping exactly once.
		desc.cpuDispatcher = dispatcher;
		desc.filterShader = filter;
		desc.filterCallback = world;
		desc.simulationEventCallback = world;
		world->scene = sdk->createScene(desc);
		if (!world->scene) {
			WARN_PRINT_ONCE("PhysX scene allocation failed.");
			return nullptr;
		}
		for (GodotCollisionObject3D *obj : space->get_objects()) {
			if (obj->get_type() == GodotCollisionObject3D::TYPE_BODY && !add_actor(*world, static_cast<GodotBody3D *>(obj))) {
				WARN_PRINT_ONCE("PhysX actor allocation, shape cooking or mass setup failed.");
				return nullptr;
			}
		}
		for (const RebotJoint &plan : plans) {
			auto **a = world->actors.getptr(plan.source->get_body_ptr()[0]);
			auto **b = world->actors.getptr(plan.source->get_body_ptr()[1]);
			if (!a || !b) {
				return nullptr;
			}
			auto *joint = plan.create(*sdk, *a, *b, px(plan.a), px(plan.b));
			if (!joint) {
				return nullptr;
			}
			joint->setConstraintFlag(PxConstraintFlag::eCOLLISION_ENABLED, !plan.source->is_disabled_collisions_between_bodies());
			if (plan.break_force > 0 || plan.break_torque > 0) {
				joint->setBreakForce(plan.break_force > 0 ? plan.break_force : PX_MAX_F32, plan.break_torque > 0 ? plan.break_torque : PX_MAX_F32);
				world->breakable.insert(joint, plan.source->get_self());
			}
			world->joints.push_back(joint);
			world->native_joints.insert(plan.source, joint);
			if (trace) {
				print_line(vformat("REBOT_JOINT type=%s", String(joint->getConcreteTypeName())));
			}
		}
		for (const LinkPlan &plan : links) {
			const auto *link = plan.link;
			auto *a = world->actors[plan.a];
			auto *b = world->actors[plan.b];
			PxJoint *joint = nullptr;
			if (link->mode == PhysXLink3D::MODE_FIXED) {
				joint = PxFixedJointCreate(*sdk, a, px(link->frame_a), b, px(link->frame_b));
			} else if (link->mode == PhysXLink3D::MODE_GEAR || link->mode == PhysXLink3D::MODE_RACK_AND_PINION) {
				// A hinge whose limits collapse becomes a PxFixedJoint; the SDK rejects it, so check first.
				const PxJoint *coupled[2] = {};
				for (int side = 0; side < 2; ++side) {
					if (plan.coupled[side]) {
						PxJoint **native = world->native_joints.getptr(plan.coupled[side]);
						const PxType type = native ? (*native)->getConcreteType() : PxType(PxJointConcreteType::eFIXED);
						const bool prismatic = side == 1 && link->mode == PhysXLink3D::MODE_RACK_AND_PINION;
						if (type != PxJointConcreteType::eD6 && type != (prismatic ? PxJointConcreteType::ePRISMATIC : PxJointConcreteType::eREVOLUTE)) {
							WARN_PRINT_ONCE("PhysXLink3D inactive: a coupled joint simulates as a fixed joint (collapsed limits) or is not in this space.");
							native = nullptr;
						}
						coupled[side] = native ? *native : nullptr;
					}
				}
				if (plan.coupled[0] && !(coupled[0] && coupled[1])) {
					continue;
				}
				if (link->mode == PhysXLink3D::MODE_GEAR) {
					auto *gear = PxGearJointCreate(*sdk, a, px(link->frame_a), b, px(link->frame_b));
					if (gear) {
						gear->setGearRatio(link->ratio);
						if (coupled[0] && !gear->setHinges(coupled[0], coupled[1])) {
							gear->release();
							gear = nullptr;
						}
					}
					joint = gear;
				} else {
					auto *rack = PxRackAndPinionJointCreate(*sdk, a, px(link->frame_a), b, px(link->frame_b));
					if (rack) {
						rack->setRatio(link->ratio);
						if (coupled[0] && !rack->setJoints(coupled[0], coupled[1])) {
							rack->release();
							rack = nullptr;
						}
					}
					joint = rack;
				}
			} else {
				auto *distance = PxDistanceJointCreate(*sdk, a, px(link->frame_a), b, px(link->frame_b));
				if (distance) {
					distance->setMinDistance(link->min_distance);
					distance->setMaxDistance(link->max_distance);
					distance->setTolerance(0.001f);
					distance->setStiffness(link->stiffness);
					distance->setDamping(link->damping);
					distance->setDistanceJointFlag(PxDistanceJointFlag::eMIN_DISTANCE_ENABLED, link->min_distance > 0);
					distance->setDistanceJointFlag(PxDistanceJointFlag::eMAX_DISTANCE_ENABLED, true);
					distance->setDistanceJointFlag(PxDistanceJointFlag::eSPRING_ENABLED, link->stiffness > 0 || link->damping > 0);
				}
				joint = distance;
			}
			if (!joint) {
				WARN_PRINT_ONCE("PhysXLink3D allocation failed. Custom links are inactive in compatibility spaces.");
				return nullptr;
			}
			joint->setConstraintFlag(PxConstraintFlag::eCOLLISION_ENABLED, link->collide_connected);
			joint->setBreakForce(link->break_force > 0 ? link->break_force : PX_MAX_F32,
					link->mode != PhysXLink3D::MODE_DISTANCE && link->break_torque > 0 ? link->break_torque : PX_MAX_F32);
			world->joints.push_back(joint);
			world->links.insert(joint, link->get_instance_id());
			if (trace) {
				print_line(vformat("REBOT_LINK type=%s", String(joint->getConcreteTypeName())));
			}
		}
		return world;
	}

	// Force or torque that held a scene joint together in the last completed step.
	float joint_load(RID p_joint, bool p_torque) const {
		GodotJoint3D *source = joint_owner.get_or_null(p_joint);
		if (!source || source->get_body_count() < 1) {
			return 0.0f;
		}
		World *const *world = worlds.getptr(source->get_body_ptr()[0]->get_space());
		PxJoint *const *native = world ? (*world)->native_joints.getptr(source) : nullptr;
		if (!native || !(*native)->getConstraint()) {
			return 0.0f;
		}
		PxVec3 force(0.f);
		PxVec3 torque(0.f);
		(*native)->getConstraint()->getForce(force, torque);
		return p_torque ? torque.magnitude() : force.magnitude();
	}

	void publish_frame(const World &world, GodotSpace3D *space, uint64_t elapsed) {
		PxSimulationStatistics stats;
		world.scene->getSimulationStatistics(stats);
		Dictionary frame;
		frame["space"] = space->get_self().get_id();
		frame["solve_us"] = elapsed;
		frame["pairs"] = stats.nbDiscreteContactPairsWithContacts;
		frame["adds"] = stats.getNbBroadPhaseAdds();
		frame["removes"] = stats.getNbBroadPhaseRemoves();
		frame["constraint_bytes"] = stats.requiredContactConstraintMemory;
		frame["contacts"] = world.samples;
		frame["joints"] = world.joints.size();
		frame["active_constraints"] = stats.nbActiveConstraints;
		frame["tick"] = PhysXSimulation::get_tick();
		frame["delta"] = PhysXSimulation::get_last_step();
		frame["paused"] = PhysXSimulation::is_paused();
		frame["speed"] = PhysXSimulation::get_speed();
		Array bodies;
		int asleep = 0;
		int awake = 0;
		for (const auto &entry : world.actors) {
			if (entry.key->get_mode() <= PS3DE::BODY_MODE_KINEMATIC) {
				continue;
			}
			auto *actor = static_cast<PxRigidDynamic *>(entry.value);
			const bool sleeping = actor->isSleeping();
			if (sleeping) {
				asleep++;
			} else {
				awake++;
			}
			if (bodies.size() >= 128) {
				continue;
			}
			auto *node = Object::cast_to<Node>(ObjectDB::get_instance(entry.key->get_instance_id()));
			String path = node && node->is_inside_tree() ? String(node->get_path()) : String();
			bodies.push_back(Array{ path, gd((actor->getGlobalPose() * actor->getCMassLocalPose()).p),
					gd(actor->getLinearVelocity()), gd(actor->getAngularVelocity()), sleeping, entry.key->get_collision_layer() });
		}
		frame["bodies"] = bodies;
		frame["sleeping"] = asleep;
		frame["awake"] = awake;
		Array anchors;
		for (PxJoint *joint : world.joints) {
			if (anchors.size() >= 128) {
				break;
			}
			PxRigidActor *a = nullptr;
			PxRigidActor *b = nullptr;
			joint->getActors(a, b);
			if (a && b) {
				anchors.push_back(Array{ gd(a->getGlobalPose() * joint->getLocalPose(PxJointActorIndex::eACTOR0)),
						gd(b->getGlobalPose() * joint->getLocalPose(PxJointActorIndex::eACTOR1)) });
			}
		}
		frame["anchors"] = anchors;
		if (trace) {
			print_line(vformat("REBOT_FRAME solve_us=%d awake=%d sleeping=%d anchors=%d contacts=%d", elapsed, awake, asleep, anchors.size(), world.samples.size()));
		}
#ifdef DEBUG_ENABLED
		if (stream_frames && EngineDebugger::is_active()) {
			EngineDebugger::get_singleton()->send_message("rebot_physx:frame", Array{ frame });
		}
#endif
	}

	void advance(World &world, GodotSpace3D *space, real_t delta) {
		space->lock();
		space->set_last_step(delta);
		int moving = 0;
		for (const auto &entry : world.actors) {
			GodotBody3D *body = entry.key;
			PxRigidActor *actor = entry.value;
			if (body->is_active()) {
				body->integrate_forces(delta);
				moving++;
			}
			const PxTransform pose = px(body->get_transform());
			if (!gd(actor->getGlobalPose()).is_equal_approx(body->get_transform())) {
				actor->setGlobalPose(pose, false);
			}
			if (body->get_mode() == PS3DE::BODY_MODE_STATIC) {
				continue;
			}
			PxRigidDynamic *dynamic = static_cast<PxRigidDynamic *>(actor);
			if (body->get_mode() == PS3DE::BODY_MODE_KINEMATIC) {
				if (body->is_active()) {
					dynamic->setKinematicTarget(px(body->new_transform));
				}
			} else if (body->is_active()) {
				dynamic->setLinearVelocity(px(body->get_linear_velocity()));
				dynamic->setAngularVelocity(px(body->get_angular_velocity()));
			} else if (!dynamic->isSleeping()) {
				dynamic->putToSleep();
			}
		}
		space->update();
		// Retain Rebot's area overlap/override pipeline. Body-body constraints
		// must not be solved again by GodotStep3D in a PhysX space.
		const auto &areas = space->get_moved_area_list();
		while (areas.first()) {
			space->area_remove_from_moved_list(const_cast<SelfList<GodotArea3D> *>(areas.first()));
		}
		HashSet<GodotConstraint3D *> processed;
		for (GodotCollisionObject3D *obj : space->get_objects()) {
			if (obj->get_type() != GodotCollisionObject3D::TYPE_AREA) {
				continue;
			}
			for (auto *constraint : static_cast<GodotArea3D *>(obj)->get_constraints()) {
				if (processed.has(constraint)) {
					continue;
				}
				processed.insert(constraint);
				if (constraint->setup(delta) && constraint->pre_solve(delta)) {
					constraint->solve(delta);
				}
			}
		}
		world.sampling = (trace || stream_frames) && world.steps % 10 == 0;
		if (world.sampling) {
			world.samples.clear();
		}
		const uint64_t start = world.sampling ? OS::get_singleton()->get_ticks_usec() : 0;
		world.scene->simulate(delta);
		PxU32 error = 0;
		if (!world.scene->fetchResults(true, &error) || error) {
			space->unlock();
			retire(space);
			ERR_FAIL_MSG("PhysX fetchResults failed. Discarding the failed scene.");
		}
		const uint64_t elapsed = world.sampling ? OS::get_singleton()->get_ticks_usec() - start : 0;
		// A failed step must never publish NaNs to the scene or broadphase.
		for (const auto &entry : world.actors) {
			if (entry.key->get_mode() > PS3DE::BODY_MODE_KINEMATIC) {
				auto *actor = static_cast<PxRigidDynamic *>(entry.value);
				if (!actor->getGlobalPose().isValid() || !actor->getLinearVelocity().isFinite() || !actor->getAngularVelocity().isFinite()) {
					space->unlock();
					retire(space);
					ERR_FAIL_MSG("Rejected invalid PhysX state; scene will be rebuilt.");
				}
			}
		}
		// Mark the node before the next topology check. Never invoke scripts under the lock.
		for (const auto &entry : world.breakable) {
			if (entry.key->getConstraintFlags().isSet(PxConstraintFlag::eBROKEN)) {
				Joint3D *node = Joint3D::rebot_find(entry.value);
				if (node) {
					node->rebot_mark_broken();
				}
			}
		}
		for (const auto &entry : world.links) {
			if (entry.key->getConstraintFlags().isSet(PxConstraintFlag::eBROKEN)) {
				auto *link = Object::cast_to<PhysXLink3D>(ObjectDB::get_instance(entry.value));
				if (link && !link->broken) {
					link->broken = true;
					link->call_deferred(SNAME("emit_signal"), SNAME("broken"));
				}
			}
		}
		world.steps++;
		for (const auto &entry : world.actors) {
			GodotBody3D *body = entry.key;
			if (body->get_mode() == PS3DE::BODY_MODE_STATIC) {
				continue;
			}
			if (body->get_mode() == PS3DE::BODY_MODE_KINEMATIC) {
				if (body->is_active()) {
					body->integrate_velocities(delta);
				}
				continue;
			}
			auto *actor = static_cast<PxRigidDynamic *>(entry.value);
			if (!body->is_active() && actor->isSleeping()) {
				continue;
			}
			body->set_active(true);
			body->set_linear_velocity(gd(actor->getLinearVelocity()));
			body->set_angular_velocity(gd(actor->getAngularVelocity()));
			const Transform3D transform = gd(actor->getGlobalPose());
			body->_set_transform(transform);
			body->_set_inv_transform(transform.inverse());
			body->_update_transform_dependent();
			if (body->fi_callback_data || body->body_state_callback.is_valid()) {
				space->body_add_to_state_query_list(&body->direct_state_query_list);
			}
			if (body->sleep_test(delta)) {
				body->set_linear_velocity(Vector3());
				body->set_angular_velocity(Vector3());
				body->set_active(false);
				actor->putToSleep();
			}
		}
		space->set_active_objects(moving);
		space->unlock();
		if (world.sampling) {
			publish_frame(world, space, elapsed);
		}
	}

public:
	RebotPhysXServer() : GodotPhysicsServer3D(false) {}

	void init() override {
		GodotPhysicsServer3D::init();
		trace = OS::get_singleton()->get_environment("REBOT_PHYSX_TRACE") == "1";
#ifdef DEBUG_ENABLED
		stream_frames = EngineDebugger::is_active() && bool(ProjectSettings::get_singleton()->get_setting("debug/physx/stream_frames", false));
#endif
		foundation = PxCreateFoundation(PX_PHYSICS_VERSION, allocator, errors);
		if (foundation) {
			sdk = PxCreatePhysics(PX_PHYSICS_VERSION, *foundation, PxTolerancesScale());
		}
		if (sdk) {
			dispatcher = PxDefaultCpuDispatcherCreate(1);
		}
		PhysXLink3D::server_active = dispatcher != nullptr;
		PhysXSimulation::reset_controls();
#ifdef DEBUG_ENABLED
		if (EngineDebugger::is_active()) {
			EngineDebugger::register_message_capture("rebot_physx", EngineDebugger::Capture(nullptr, &RebotPhysXServer::capture));
		}
#endif
		if (OS::get_singleton()->get_environment("REBOT_PHYSX_GPU") == "1") {
			WARN_PRINT("PhysX GPU requested but CUDA dynamics are not linked in this CPU build. Using CPU simulation.");
		}
		if (trace || OS::get_singleton()->is_stdout_verbose()) {
			print_line(dispatcher ? "REBOT_PHYSX_DEVICE active=CPU gpu_compiled=false" : "REBOT_PHYSX_DEVICE active=compatibility gpu_compiled=false");
		}
	}

	float pin_joint_get_applied_force(RID p_joint) const override { return joint_load(p_joint, false); }
	float hinge_joint_get_applied_force(RID p_joint) const override { return joint_load(p_joint, false); }
	float hinge_joint_get_applied_torque(RID p_joint) const override { return joint_load(p_joint, true); }
	float slider_joint_get_applied_force(RID p_joint) const override { return joint_load(p_joint, false); }
	float slider_joint_get_applied_torque(RID p_joint) const override { return joint_load(p_joint, true); }
	float cone_twist_joint_get_applied_force(RID p_joint) const override { return joint_load(p_joint, false); }
	float cone_twist_joint_get_applied_torque(RID p_joint) const override { return joint_load(p_joint, true); }
	float generic_6dof_joint_get_applied_force(RID p_joint) const override { return joint_load(p_joint, false); }
	float generic_6dof_joint_get_applied_torque(RID p_joint) const override { return joint_load(p_joint, true); }

	void step(real_t delta) override {
		if (!active || delta <= 0) {
			return;
		}
		// A held solver leaves every pose, velocity and area state untouched.
		delta = PhysXSimulation::consume(delta);
		if (delta <= 0) {
			return;
		}
		_update_shapes();
		active_objects = island_count = collision_pairs = 0;
		for (auto *space : active_spaces) {
			// Drain pending mass and shape updates before comparing the topology.
			space->setup();
			World *world = prepare(space);
			if (!world) {
				retire(space);
				WARN_PRINT_ONCE("PhysX unsupported space or SDK unavailable; using GodotPhysics3D for this space. PhysXLink3D constraints are inactive.");
				stepper->step(space, delta);
			} else {
				advance(*world, space, delta);
			}
			active_objects += space->get_active_objects();
			collision_pairs += space->get_collision_pairs();
		}
	}

	void free_rid(RID rid) override {
		if (space_owner.owns(rid)) {
			retire(space_owner.get_or_null(rid));
		} else if (body_owner.owns(rid)) {
			retire(body_owner.get_or_null(rid)->get_space());
		}
		GodotPhysicsServer3D::free_rid(rid);
	}

	void finish() override {
		PhysXLink3D::server_active = false;
#ifdef DEBUG_ENABLED
		if (EngineDebugger::has_capture("rebot_physx")) {
			EngineDebugger::unregister_message_capture("rebot_physx");
		}
#endif
		while (!worlds.is_empty()) {
			retire(worlds.begin()->key);
		}
		if (dispatcher) {
			dispatcher->release();
		}
		if (sdk) {
			sdk->release();
		}
		if (foundation) {
			foundation->release();
		}
		GodotPhysicsServer3D::finish();
	}
};

PhysicsServer3D *create_rebot_physx() {
	// Scene data stays serialized on the server thread; PhysX dispatches
	// its own worker jobs and fetchResults joins them before writeback.
	return memnew(PhysicsServer3DWrapMT(memnew(RebotPhysXServer), false));
}
