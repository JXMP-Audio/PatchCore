/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-PHASE: phaser (4 or 8 all-pass stages) and flanger (a very short moving delay), stereo. No Rack dependency.
 */

#pragma once

#include "Chorus.hpp"

namespace jxmp {
namespace phase {

enum Mode { FLANGER, PHASER8, PHASER4 };

struct Settings {
	Mode mode = PHASER4;
	float rate = 0.4f;      // Hz
	float depth = 0.6f;     // 0..1
	float centre = 0.5f;    // 0..1: 150 Hz to 4 kHz, or 8 ms to 0.4 ms
	float feedback = 0.3f;  // -1..1
	float spread = 0.5f;    // 0..1: the right side up to half a turn behind
	float mix = 0.5f;       // 0..1
};

struct Phaser {
	/** Where the sweep is on each side: Hz of the notches' middle, or ms (for the window) */
	float place[2] = {800.f, 800.f};
	float turn = 0.f;

	void setSampleRate(float fs) {
		if (fs == rate)
			return;
		rate = fs;
		for (Side& s : sides) {
			s = Side();
			s.line.resize((int) (fs * 0.03f));
		}
	}

	void process(float inL, float inR, const Settings& set, float* outL, float* outR) {
		const float dt = 1.f / rate, tau = 2.f * float(M_PI);
		turn += set.rate * dt;
		turn -= std::floor(turn);
		// Another mode: the effect fades out, changes and comes back
		if (set.mode != mode) {
			duck = std::max(0.f, duck - dt / 0.012f);
			if (duck <= 0.f) {
				mode = set.mode;
				for (Side& s : sides) {
					std::fill(s.z, s.z + 8, 0.f);
					s.last = 0.f;
				}
			}
		}
		else
			duck = std::min(1.f, duck + dt / 0.012f);
		smoothCentre += (set.centre - smoothCentre) * std::min(1.f, dt * 80.f);
		smoothDepth += (set.depth - smoothDepth) * std::min(1.f, dt * 80.f);
		smoothBack += (std::max(-0.93f, std::min(0.93f, set.feedback)) - smoothBack) * std::min(1.f, dt * 80.f);
		smoothMix += (set.mix - smoothMix) * std::min(1.f, dt * 80.f);
		const float wetGain = std::sin(smoothMix * tau / 4.f) * duck, dryGain = std::cos(smoothMix * tau / 4.f * (0.5f + 0.5f * duck));
		const float in[2] = {inL, inR};
		float* const out[2] = {outL, outR};
		for (int c = 0; c < 2; ++c) {
			Side& s = sides[c];
			const float x = std::isfinite(in[c]) ? std::max(-24.f, std::min(24.f, in[c])) : 0.f;
			const float lfo = std::sin(tau * (turn + (c ? 0.5f * set.spread : 0.f)));
			float wet;
			// The line always listens, so another mode finds it full
			s.line.write(mode == FLANGER ? x + bound(smoothBack * s.last) : x);
			if (mode == FLANGER) {
				const float ms = std::min(12.f, std::max(0.12f, 8.f * std::pow(0.05f, smoothCentre) * std::pow(2.f, -1.8f * smoothDepth * lfo)));
				place[c] = ms;
				wet = s.line.read(ms * 0.001f * rate);
			}
			else {
				const float hz = std::min(0.4f * rate, 150.f * std::pow(27.f, smoothCentre) * std::pow(2.f, 1.8f * smoothDepth * lfo));
				place[c] = hz;
				const float t = std::tan(float(M_PI) * hz * dt), a = (t - 1.f) / (t + 1.f);
				wet = x + bound(smoothBack * s.last);
				for (int k = 0; k < (mode == PHASER8 ? 8 : 4); ++k) {
					const float y = a * wet + s.z[k];
					s.z[k] = wet - a * y;
					wet = y;
				}
			}
			s.last = wet;
			*out[c] = x * dryGain + wet * wetGain;
		}
	}

private:
	/** The way back stays a sound, never a howl */
	static float bound(float x) { return 12.f * std::tanh(x / 12.f); }
	struct Side {
		chorus::DelayLine line;
		float z[8] = {}, last = 0.f;
	};
	Side sides[2];
	Mode mode = PHASER4;
	float rate = 0.f, duck = 1.f, smoothCentre = 0.5f, smoothDepth = 0.6f, smoothBack = 0.f, smoothMix = 0.5f;
};

} // namespace phase
} // namespace jxmp
