/**************************************************************************/
/*  rebot_palette.h                                                       */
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

// SPDX-License-Identifier: MIT
// Copyright (c) Rebot contributors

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
