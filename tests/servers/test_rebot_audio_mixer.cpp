/**************************************************************************/
/*  test_rebot_audio_mixer.cpp                                            */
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

#include "tests/test_macros.h"

TEST_FORCE_LINK(test_rebot_audio_mixer)

#include "core/math/math_funcs.h"
#include "scene/resources/audio/audio_stream.h"
#include "servers/audio/audio_driver.h"
#include "servers/audio/audio_driver_dummy.h"
#include "servers/audio/audio_server.h"
#include "servers/audio/rebot_mix_kernel.h"

namespace TestRebotAudioMixer {

constexpr int MIX_RATE = 48000;
constexpr int BLOCK = 512;
constexpr float PCM_SCALE = 1.0f / 2147481600.0f; // ((1 << 20) - 1) << 11

// Endless source with a value computed from the frame index.
class GeneratedPlayback : public AudioStreamPlayback {
	GDSOFTCLASS(GeneratedPlayback, AudioStreamPlayback);

public:
	float (*generator)(int64_t p_frame) = nullptr;
	int64_t position = 0;

	virtual void start(double p_from_pos = 0.0) override { position = 0; }
	virtual bool is_playing() const override { return true; }
	virtual int mix(AudioFrame *p_buffer, float p_rate_scale, int p_frames) override {
		for (int i = 0; i < p_frames; i++) {
			const float value = generator(position++);
			p_buffer[i] = AudioFrame(value, value);
		}
		return p_frames;
	}
};

// Runs the real server on the dummy driver without its thread, so every frame is
// requested by the test and the result does not depend on timing.
class OfflineServer {
	AudioDriverDummy *driver = AudioDriverDummy::get_dummy_singleton();
	AudioServer *server = nullptr;

public:
	OfflineServer() {
		driver->set_use_threads(false);
		driver->set_mix_rate(MIX_RATE);
		driver->set_speaker_mode(AudioDriver::SPEAKER_MODE_STEREO);
		driver->init();
		driver->set_singleton();
		server = memnew(AudioServer);
		server->init();
	}

	~OfflineServer() {
		server->finish();
		memdelete(server);
		driver->set_use_threads(true);
		driver->set_mix_rate(-1);
	}

	AudioServer *operator->() { return server; }

	int add_bus(const String &p_name, const StringName &p_send) {
		server->add_bus();
		const int index = server->get_bus_count() - 1;
		server->set_bus_name(index, p_name);
		server->set_bus_send(index, p_send);
		return index;
	}

	Ref<GeneratedPlayback> play(float (*p_generator)(int64_t), const HashMap<StringName, float> &p_buses, float p_highshelf_gain = 0) {
		Ref<GeneratedPlayback> playback;
		playback.instantiate();
		playback->generator = p_generator;
		HashMap<StringName, Vector<AudioFrame>> volumes;
		for (const KeyValue<StringName, float> &entry : p_buses) {
			Vector<AudioFrame> pairs;
			pairs.resize(AuSC::MAX_CHANNELS_PER_BUS);
			pairs.fill(AudioFrame(entry.value, entry.value));
			volumes[entry.key] = pairs;
		}
		server->start_playback_stream(playback, volumes, 0, 1, p_highshelf_gain, 5000);
		return playback;
	}

	// Left channel of the final output.
	Vector<float> render(int p_frames) {
		Vector<int32_t> pcm;
		pcm.resize(p_frames * 2);
		driver->mix_audio(p_frames, pcm.ptrw());
		Vector<float> result;
		result.resize(p_frames);
		for (int i = 0; i < p_frames; i++) {
			result.write[i] = pcm[i * 2] * PCM_SCALE;
		}
		return result;
	}
};

float constant_signal(int64_t p_frame) {
	return 0.5f;
}

float test_tone(int64_t p_frame) {
	return 0.25f * Math::sin(p_frame * Math::TAU * 9000.0 / MIX_RATE) + 0.25f * Math::sin(p_frame * Math::TAU * 300.0 / MIX_RATE);
}

// One impulse for every frame of a 24 fps shot: 48000 / 24 = 2000 audio frames.
constexpr int FRAMES_PER_PICTURE = 2000;
float picture_impulses(int64_t p_frame) {
	return p_frame % FRAMES_PER_PICTURE == 0 ? 0.75f : 0.0f;
}

float largest_step(const Vector<float> &p_samples) {
	float largest = 0;
	for (int i = 1; i < p_samples.size(); i++) {
		largest = MAX(largest, Math::abs(p_samples[i] - p_samples[i - 1]));
	}
	return largest;
}

TEST_SUITE("[RebotAudio]") {
	TEST_CASE("[RebotAudio] Consecutive gain ramps join without a step") {
		AudioFrame blocks[2][BLOCK];
		for (AudioFrame(&block)[BLOCK] : blocks) {
			for (AudioFrame &frame : block) {
				frame = AudioFrame(1, -1);
			}
		}
		const AudioFrame first_peak = rebot::audio::apply_gain_ramped(blocks[0], 0.0f, 1.0f, BLOCK);
		rebot::audio::apply_gain_ramped(blocks[1], 1.0f, 0.0f, BLOCK);

		CHECK(blocks[0][0].left == 0.0f);
		CHECK(blocks[0][BLOCK / 2].left == doctest::Approx(0.5));
		CHECK(blocks[1][0].left == 1.0f);
		CHECK(blocks[1][0].left - blocks[0][BLOCK - 1].left == doctest::Approx(1.0 / BLOCK));
		CHECK(first_peak.left == blocks[0][BLOCK - 1].left);
		CHECK(first_peak.right == -blocks[0][BLOCK - 1].right);
	}

	TEST_CASE("[RebotAudio] PCM conversion clips and never converts NaN") {
		CHECK(rebot::audio::to_pcm32(0.0f) == 0);
		CHECK(rebot::audio::to_pcm32(1.0f) == 2147481600);
		CHECK(rebot::audio::to_pcm32(-1.0f) == -2147481600);
		CHECK(rebot::audio::to_pcm32(4.0f) == rebot::audio::to_pcm32(1.0f));
		CHECK(rebot::audio::to_pcm32(-float(Math::INF)) == rebot::audio::to_pcm32(-1.0f));
		CHECK(rebot::audio::to_pcm32(float(Math::NaN)) == 0);
	}

	TEST_CASE("[RebotAudio] Interleaved output only touches its own speaker pair") {
		const AudioFrame source[2] = { AudioFrame(1, -1), AudioFrame(0, 1) };
		int32_t output[8];
		for (int32_t &sample : output) {
			sample = 7;
		}
		rebot::audio::write_pcm32(&output[2], source, 2, 4);
		CHECK(output[0] == 7);
		CHECK(output[1] == 7);
		CHECK(output[2] == 2147481600);
		CHECK(output[3] == -2147481600);
		CHECK(output[4] == 7);
		CHECK(output[7] == 2147481600);
	}

	TEST_CASE("[RebotAudio] Muting and changing a bus volume does not click") {
		OfflineServer server;
		server.play(constant_signal, { { "Master", 1.0f } });
		CHECK(server.render(BLOCK * 2)[BLOCK * 2 - 1] == doctest::Approx(0.5).epsilon(0.001));

		server->set_bus_mute(0, true);
		const Vector<float> muting = server.render(BLOCK * 2);
		CHECK(muting[0] == doctest::Approx(0.5).epsilon(0.001));
		CHECK(largest_step(muting) < 0.002f);
		CHECK(muting[BLOCK] == 0.0f);

		server->set_bus_mute(0, false);
		server->set_bus_volume_linear(0, 0.5f);
		const Vector<float> restoring = server.render(BLOCK * 2);
		CHECK(largest_step(restoring) < 0.002f);
		CHECK(restoring[BLOCK] == doctest::Approx(0.25).epsilon(0.001));
	}

	TEST_CASE("[RebotAudio] A soloed bus stays audible through an intermediate bus") {
		OfflineServer server;
		server.add_bus("Group", "Master");
		const int voice = server.add_bus("Voice", "Group");
		server.add_bus("Music", "Master");
		server.play(constant_signal, { { "Voice", 1.0f } });
		server.play(constant_signal, { { "Music", 0.5f } });

		CHECK(server.render(BLOCK * 2)[BLOCK * 2 - 1] == doctest::Approx(0.75).epsilon(0.001));
		server->set_bus_solo(voice, true);
		CHECK(server.render(BLOCK * 2)[BLOCK * 2 - 1] == doctest::Approx(0.5).epsilon(0.001));
	}

	TEST_CASE("[RebotAudio] Filtering is independent of how many buses receive a playback") {
		Vector<float> single;
		Vector<float> split;
		{
			OfflineServer server;
			server.add_bus("A", "Master");
			server.play(test_tone, { { "A", 1.0f } }, 0.25f);
			single = server.render(BLOCK * 8);
		}
		{
			OfflineServer server;
			server.add_bus("A", "Master");
			server.add_bus("B", "Master");
			server.play(test_tone, { { "A", 0.5f }, { "B", 0.5f } }, 0.25f);
			split = server.render(BLOCK * 8);
		}
		float difference = 0;
		float loudest = 0;
		for (int i = 0; i < single.size(); i++) {
			difference = MAX(difference, Math::abs(single[i] - split[i]));
			loudest = MAX(loudest, Math::abs(single[i]));
		}
		CHECK(loudest > 0.1f);
		CHECK(difference < 0.0001f);
	}

	TEST_CASE("[RebotAudio] Impulses stay on picture boundaries over a 96 frame shot") {
		OfflineServer server;
		server.play(picture_impulses, { { "Master", 1.0f } });

		// Uneven requests, like those of a real driver, must not move anything.
		const int requests[4] = { 333, 2000, 7, 1024 };
		int64_t frame = 0;
		int impulses = 0;
		int misplaced = 0;
		for (int i = 0; frame < 96 * FRAMES_PER_PICTURE; i++) {
			for (float sample : server.render(requests[i % 4])) {
				if (sample > 0.1f) {
					misplaced += frame != int64_t(impulses) * FRAMES_PER_PICTURE + AuSC::LOOKAHEAD_BUFFER_SIZE;
					impulses++;
				}
				frame++;
			}
		}
		CHECK(impulses >= 96);
		CHECK(misplaced == 0);
	}

	TEST_CASE("[RebotAudio] Too many buses are rejected instead of overflowing") {
		OfflineServer server;
		HashMap<StringName, float> buses;
		for (int i = 0; i <= AuSC::MAX_BUSES_PER_PLAYBACK; i++) {
			buses[itos(i)] = 1.0f;
		}
		ERR_PRINT_OFF;
		Ref<GeneratedPlayback> playback = server.play(constant_signal, buses);
		ERR_PRINT_ON;
		CHECK_FALSE(server->is_playback_active(playback));
	}
}

} // namespace TestRebotAudioMixer
