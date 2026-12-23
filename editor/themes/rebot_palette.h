// SPDX-License-Identifier: MIT
// Copyright (c) Rebot contributors

#pragma once

#include "core/math/color.h"

// Shared by the native widget generator and the Hub's semantic theme variations.
struct RebotPalette {
	Color canvas, rail, panel, raised, stroke, text, muted, accent, action, selected, highlight, success, warning, error;

	static RebotPalette get(bool p_dark) {
		if (p_dark) {
			return { Color::hex(0x181c23ff), Color::hex(0x12161dff), Color::hex(0x212731ff), Color::hex(0x2d3644ff),
				Color::hex(0x354050ff), Color::hex(0xf2f5fbff), Color::hex(0xabb9caff), Color::hex(0x82b6ffff),
				Color::hex(0x2263d5ff), Color::hex(0x203959ff), Color::hex(0x62dbd2ff), Color::hex(0x67d79cff),
				Color::hex(0xffc36bff), Color::hex(0xff888cff) };
		}
		return { Color::hex(0xf4f6faff), Color::hex(0xe7ecf4ff), Color::hex(0xffffffff), Color::hex(0xe6edf7ff),
			Color::hex(0xd0d9e6ff), Color::hex(0x182538ff), Color::hex(0x4e6179ff), Color::hex(0x174faeff),
			Color::hex(0x1d58c3ff), Color::hex(0xd4e5ffff), Color::hex(0x06726dff), Color::hex(0x096741ff),
			Color::hex(0x8f5100ff), Color::hex(0xb21c30ff) };
	}
};
