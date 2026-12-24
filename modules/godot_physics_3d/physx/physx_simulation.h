/**************************************************************************/
/*  physx_simulation.h                                                    */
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

#include "core/object/class_db.h"

#include <atomic>

// Stepping controls for the PhysX server: scripts call these statistics, the
// editor's physics dock reaches the same state through the debugger channel.
// Pausing freezes the solver, not the scene tree: `_physics_process` keeps
// running at the project tick rate while bodies hold their pose.
class PhysXSimulation : public Object {
	GDCLASS(PhysXSimulation, Object);
	friend class RebotPhysXServer;
	inline static std::atomic<bool> paused = false;
	inline static std::atomic<int> pending_steps = 0;
	inline static std::atomic<float> speed = 1.0f;
	inline static std::atomic<uint64_t> ticks = 0;
	inline static std::atomic<float> last_step = 0.0f;

	// Returns the time the solver must advance now, or zero to hold.
	static real_t consume(real_t p_delta) {
		if (paused.load()) {
			int left = pending_steps.load();
			while (left > 0 && !pending_steps.compare_exchange_weak(left, left - 1)) {
			}
			if (left <= 0) {
				return 0;
			}
		}
		const real_t advanced = p_delta * speed.load();
		last_step.store(float(advanced));
		ticks.fetch_add(1);
		return advanced;
	}

protected:
	static void _bind_methods() {
		ClassDB::bind_static_method("PhysXSimulation", D_METHOD("set_paused", "value"), &PhysXSimulation::set_paused);
		ClassDB::bind_static_method("PhysXSimulation", D_METHOD("is_paused"), &PhysXSimulation::is_paused);
		ClassDB::bind_static_method("PhysXSimulation", D_METHOD("step", "count"), &PhysXSimulation::step, DEFVAL(1));
		ClassDB::bind_static_method("PhysXSimulation", D_METHOD("set_speed", "value"), &PhysXSimulation::set_speed);
		ClassDB::bind_static_method("PhysXSimulation", D_METHOD("get_speed"), &PhysXSimulation::get_speed);
		ClassDB::bind_static_method("PhysXSimulation", D_METHOD("get_tick"), &PhysXSimulation::get_tick);
		ClassDB::bind_static_method("PhysXSimulation", D_METHOD("get_last_step"), &PhysXSimulation::get_last_step);
		ClassDB::bind_static_method("PhysXSimulation", D_METHOD("reset_controls"), &PhysXSimulation::reset_controls);
	}

public:
	static void set_paused(bool p_value) { paused.store(p_value); }
	static bool is_paused() { return paused.load(); }
	// Queue whole solver ticks that run even while paused; ignored when not paused.
	static void step(int p_count) {
		ERR_FAIL_COND(p_count < 1 || p_count > 100000);
		pending_steps.fetch_add(p_count);
	}
	static void set_speed(float p_value) {
		ERR_FAIL_COND(!Math::is_finite(p_value) || p_value <= 0 || p_value > 100);
		speed.store(p_value);
	}
	static float get_speed() { return speed.load(); }
	static uint64_t get_tick() { return ticks.load(); }
	static float get_last_step() { return last_step.load(); }
	static void reset_controls() {
		paused.store(false);
		pending_steps.store(0);
		speed.store(1.0f);
	}
};
