/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-BELL: struck bars, bells and bowls. Every one is a handful of pure tones that ring and die, tuned as the real thing
 * tunes them; the mallet decides how many of them wake up. No Rack dependency.
 */

#pragma once

#include <algorithm>
#include <cmath>

namespace jxmp {
namespace bell {

constexpr int kModes = 10, kMaterials = 6;

struct Material {
	const char* name;
	float ratio[kModes];  // to the note; 0 = unused
	float loud[kModes];
	float decay;          // of the lowest tone, against the DECAY knob
	float fast;           // how much faster the higher ones die: time ~ ratio^-fast
};

inline const Material& material(int m) {
	static const Material list[kMaterials] = {
	    {"WOOD", {1, 3.99f, 9.95f, 17.9f}, {1, .34f, .14f, .05f}, 0.22f, 0.95f},
	    {"VIBES", {1, 4, 10.05f, 18.1f}, {1, .22f, .07f, .03f}, 1.f, 0.75f},
	    {"KALIMBA", {1, 2, 5.42f, 6.27f, 14.7f}, {1, .16f, .2f, .12f, .05f}, 0.5f, 0.8f},
	    {"GLASS", {1, 2.76f, 5.4f, 8.93f, 13.34f}, {1, .45f, .25f, .14f, .07f}, 0.8f, 0.55f},
	    {"BELL", {.5f, 1, 1.5f, 2, 2.5f, 3, 4, 5.33f, 6.67f, 8}, {.35f, 1, .3f, .7f, .18f, .35f, .3f, .16f, .1f, .07f}, 1.5f, 0.6f},
	    {"BOWL", {0.99875f, 1.00125f, 2.83f, 2.838f, 5.42f, 8.77f, 12.86f}, {.6f, .5f, .3f, .25f, .16f, .08f, .04f}, 2.4f, 0.75f},
	};
	return list[m < 0 ? 0 : m >= kMaterials ? kMaterials - 1 : m];
}

struct Settings {
	int material = 1;
	float decay = 2.f;       // s, time to a thousandth
	float damp = 0.3f;       // s, after the key is let go
	float bright = 0.5f;     // 0..1
	float position = 0.3f;   // 0..1: middle to edge
	float hard = 0.5f;       // 0..1
};

struct Voice {
	/** How loud each tone is now, V (for the window) */
	float energy(int k) const { return std::sqrt(re[k] * re[k] + im[k] * im[k]); }

	void setSampleRate(float fs) {
		if (fs == rate)
			return;
		rate = fs;
		std::fill(re, re + kModes, 0.f);
		std::fill(im, im + kModes, 0.f);
		freq = -1.f;
	}

	/** force 0..1 */
	void strike(const Settings& s, float hz, float force) {
		force = std::max(0.f, std::min(1.f, force));
		const float hard = std::max(0.f, std::min(1.f, s.hard + 0.35f * (force - 0.8f)));
		// Small bars get small mallets, or the high notes would hardly speak
		length = std::max(2, (int) (rate * 0.006f * std::pow(0.045f, hard) * std::min(1.5f, std::sqrt(200.f / std::max(hz, 20.f)))));
		left = length;
		power = force;
	}

	/** `in` drives it instead of the mallet */
	float process(float hz, bool held, const Settings& s, float in) {
		if (hz != freq || s.decay != last.decay || s.damp != last.damp || s.bright != last.bright || s.position != last.position
		    || s.material != last.material || held != wasHeld)
			tune(hz, held, s);
		float push = 0.f;
		if (left > 0) {
			// A round blow; its area stays the same, so a soft mallet only loses the top
			push = power * (1.f - std::cos(2.f * float(M_PI) * (length - left + 0.5f) / length)) / length;
			--left;
		}
		in = std::isfinite(in) ? std::max(-12.f, std::min(12.f, in)) : 0.f;
		float out = 0.f;
		for (int k = 0; k < count; ++k) {
			const float r = re[k] * c[k] - im[k] * d[k] + push * gain[k] + in * drive[k], i = re[k] * d[k] + im[k] * c[k];
			re[k] = r;
			im[k] = i;
			out += i;
		}
		// Driven at its own pitch it would grow without end: from 8 V on it is held back
		if (std::fabs(out) > 8.f)
			for (int k = 0; k < count; ++k) {
				re[k] *= 0.98f;
				im[k] *= 0.98f;
			}
		return out;
	}

private:
	void tune(float hz, bool held, const Settings& s) {
		const Material& m = material(s.material);
		if (s.material != last.material) {
			std::fill(re, re + kModes, 0.f);
			std::fill(im, im + kModes, 0.f);
		}
		freq = hz;
		last = s;
		wasHeld = held;
		count = 0;
		float sum = 0.f;
		const float slope = m.fast + (0.5f - s.bright) * 0.9f;
		for (int k = 0; k < kModes && m.ratio[k] > 0.f; ++k) {
			count = k + 1;
			const float f = hz * m.ratio[k];
			const float time = std::max(0.004f, std::min(s.decay * m.decay, held ? 1e9f : s.damp) * std::pow(std::max(m.ratio[k], 0.5f), -slope)
			                                        * std::min(1.4f, std::pow(261.6f / std::max(hz, 20.f), 0.35f)));
			const float r = std::exp(-6.9f / (time * rate)), w = 2.f * float(M_PI) * f / rate;
			c[k] = r * std::cos(w);
			d[k] = r * std::sin(w);
			// In the middle of a bar the second tone hardly speaks, near the edge everything does
			const float where = k == 0 || m.ratio[k] < 1.6f ? 1.f : 0.25f + 0.75f * std::fabs(std::sin((0.12f + 0.38f * s.position) * float(M_PI) * (k + 1)));
			const float tone = std::pow(m.ratio[k] < 1.f ? 1.f : m.ratio[k], (s.bright - 0.5f) * 1.3f);
			gain[k] = f < 0.42f * rate ? m.loud[k] * where * tone : 0.f;
			sum += gain[k];
			drive[k] = 0.5f * std::pow(1.f - r, 0.6f);
		}
		for (int k = 0; k < count; ++k) {
			gain[k] *= 7.f / std::max(sum, 0.5f);
			drive[k] *= gain[k];
		}
	}

	float re[kModes] = {}, im[kModes] = {}, c[kModes] = {}, d[kModes] = {}, gain[kModes] = {}, drive[kModes] = {};
	float rate = 0.f, freq = -1.f, power = 0.f;
	int count = 0, left = 0, length = 1;
	bool wasHeld = false;
	Settings last;
};

} // namespace bell
} // namespace jxmp
