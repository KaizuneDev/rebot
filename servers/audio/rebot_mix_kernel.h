/**************************************************************************/
/*  rebot_mix_kernel.h                                                    */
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

#include "core/math/math_funcs.h"
#include "servers/audio/audio_frame.h"

// Sample loops run by AudioServer on the audio thread. They never allocate, lock or
// reach into the object system, so each one can be tested on plain buffers.
namespace rebot::audio {

inline void clear(AudioFrame *r_buffer, uint32_t p_frames) {
	for (uint32_t i = 0; i < p_frames; i++) {
		r_buffer[i] = AudioFrame();
	}
}

inline void mix_add(AudioFrame *r_buffer, const AudioFrame *p_source, uint32_t p_frames) {
	for (uint32_t i = 0; i < p_frames; i++) {
		r_buffer[i] += p_source[i];
	}
}

// The gain of frame `i` is `p_from + (p_to - p_from) * i / p_frames`. The following block
// starts at `p_to`, so consecutive blocks join without a step or a repeated value.
inline void mix_add_ramped(AudioFrame *r_buffer, const AudioFrame *p_source, const AudioFrame &p_from, const AudioFrame &p_to, uint32_t p_frames) {
	const AudioFrame change = p_to - p_from;
	for (uint32_t i = 0; i < p_frames; i++) {
		const float position = float(i) / p_frames;
		r_buffer[i] += (p_from + change * position) * p_source[i];
	}
}

// Applies the same ramp in place and returns the absolute peak of the result.
inline AudioFrame apply_gain_ramped(AudioFrame *r_buffer, float p_from, float p_to, uint32_t p_frames) {
	const float change = p_to - p_from;
	AudioFrame peak;
	for (uint32_t i = 0; i < p_frames; i++) {
		r_buffer[i] *= p_from + change * (float(i) / p_frames);
		peak.left = MAX(peak.left, Math::abs(r_buffer[i].left));
		peak.right = MAX(peak.right, Math::abs(r_buffer[i].right));
	}
	return peak;
}

// Exponential fade for a stream that ended inside the block. A stream always leaves
// `AuSC::LOOKAHEAD_BUFFER_SIZE` (64) valid frames, and 0.94 ^ 64 is about -34 dB.
inline void fade_out_tail(AudioFrame *r_buffer, uint32_t p_from, uint32_t p_frames) {
	float gain = 1.0f;
	for (uint32_t i = p_from; i < p_frames; i++) {
		gain *= 0.94f;
		r_buffer[i] *= gain;
	}
}

// Drivers take 32-bit integers holding 21 significant bits. Out-of-range samples clip.
// NaN becomes silence, because converting it to an integer is undefined behavior.
inline int32_t to_pcm32(float p_sample) {
	if (unlikely(Math::is_nan(p_sample))) {
		return 0;
	}
	return int32_t(CLAMP(p_sample, -1.0f, 1.0f) * ((1 << 20) - 1)) * (1 << 11);
}

// `p_stride` is the number of interleaved integers per output frame.
inline void write_pcm32(int32_t *r_dest, const AudioFrame *p_source, uint32_t p_frames, uint32_t p_stride) {
	for (uint32_t i = 0; i < p_frames; i++) {
		r_dest[0] = to_pcm32(p_source[i].left);
		r_dest[1] = to_pcm32(p_source[i].right);
		r_dest += p_stride;
	}
}

inline void write_silence(int32_t *r_dest, uint32_t p_frames, uint32_t p_stride) {
	for (uint32_t i = 0; i < p_frames; i++) {
		r_dest[0] = 0;
		r_dest[1] = 0;
		r_dest += p_stride;
	}
}

} // namespace rebot::audio
