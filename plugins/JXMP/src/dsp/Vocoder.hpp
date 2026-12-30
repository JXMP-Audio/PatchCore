/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-VOX: a vocoder. Twenty bands measure the voice and open the same bands of the synth sound (the carrier). High
 * bands get some noise too, so S and T stay readable. With no carrier it has saws of its own. No Rack dependency.
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace jxmp {
namespace vox {

constexpr int kBands = 20;

/** Centre of a band, Hz: evenly spread in pitch, 120 Hz to 7.5 kHz */
inline float centre(int band) { return 120.f * std::pow(62.5f, band / float(kBands - 1)); }

/** Twenty band-passes of 24 dB/oct side by side (two state-variable filters each) */
struct Bank {
	float g[kBands], a1[kBands], s[4][kBands];
	static constexpr float kDamp = 0.26f;  // 1/Q of each of the two: narrow enough to keep the vowels apart

	Bank() {
		reset();
		tune(48000.f, 1.f);
	}
	void reset() {
		for (auto& row : s)
			std::fill(row, row + kBands, 0.f);
	}
	void tune(float sampleRate, float shift) {
		for (int k = 0; k < kBands; ++k) {
			g[k] = std::tan(float(M_PI) * std::min(centre(k) * shift / sampleRate, 0.45f));
			a1[k] = 1.f / (1.f + g[k] * (g[k] + kDamp));
		}
	}
	/** in: one value per band; out: the band-passed ones, 1 at the centre */
	void process(const float* in, float* out) {
		for (int k = 0; k < kBands; ++k) {
			float x = in[k];
			for (int n = 0; n < 4; n += 2) {
				const float hp = (x - (kDamp + g[k]) * s[n][k] - s[n + 1][k]) * a1[k];
				const float bp = hp * g[k] + s[n][k], lp = bp * g[k] + s[n + 1][k];
				s[n][k] = bp + hp * g[k];
				s[n + 1][k] = lp + bp * g[k];
				x = bp * kDamp;
			}
			out[k] = x;
		}
	}
};

struct Settings {
	float formant = 0.f;   // semitones the bands of the carrier move
	float release = 0.04f; // s
	float hiss = 0.5f;     // 0..1
	float width = 0.f;     // 0..1
	bool freeze = false;
};

struct Vocoder {
	float level[kBands] = {};  // how open each band is, V

	void setSampleRate(float fs) {
		if (fs == rate)
			return;
		rate = fs;
		voice.tune(fs, 1.f);
		voice.reset();
		synth.reset();
		shift = NAN;
	}

	void process(float in, float carrier, const Settings& set, float* outL, float* outR) {
		in = std::isfinite(in) ? std::max(-24.f, std::min(24.f, in)) : 0.f;
		carrier = std::isfinite(carrier) ? std::max(-24.f, std::min(24.f, carrier)) : 0.f;
		if (set.formant != shift) {
			shift = set.formant;
			synth.tune(rate, std::pow(2.f, shift / 12.f));
		}
		if (set.release != release) {
			release = set.release;
			fall = 1.f - std::exp(-1.f / (std::max(release, 0.005f) * rate));
			rise = 1.f - std::exp(-1.f / (0.003f * rate));
		}
		seed = seed * 1664525u + 1013904223u;
		const float noise = (int32_t) seed * (6.f / 2147483648.f) * set.hiss;
		float a[kBands], b[kBands];
		std::fill(a, a + kBands, in);
		voice.process(a, b);
		if (!set.freeze)
			for (int k = 0; k < kBands; ++k) {
				const float v = std::fabs(b[k]);
				level[k] += (v - level[k]) * (v > level[k] ? rise : fall);
			}
		for (int k = 0; k < kBands; ++k)
			a[k] = carrier + noise * kNoise(k);
		synth.process(a, b);
		float l = 0.f, r = 0.f;
		for (int k = 0; k < kBands; ++k) {
			const float v = b[k] * level[k] * gain(k), side = k & 1 ? set.width : -set.width;
			l += v * (1.f - side);
			r += v * (1.f + side);
		}
		*outL = soft(l);
		*outR = soft(r);
	}

private:
	/** Noise only where S, T and F live */
	static float kNoise(int k) { return k < 13 ? 0.f : (k - 12) / 7.f; }
	/** Both voices and synths are weaker towards the top: the bands make up for it */
	static float gain(int k) {
		static const struct Table {
			float v[kBands];
			Table() {
				for (int k = 0; k < kBands; ++k)
					v[k] = 1.1f * std::pow(centre(k) / 400.f, 0.55f);
			}
		} table;
		return table.v[k];
	}
	/** Straight up to 5 V, then round to 8 V at most: a P or a B never jumps out */
	static float soft(float x) {
		const float a = std::fabs(x);
		return a <= 5.f ? x : std::copysign(5.f + 3.f * std::tanh((a - 5.f) / 3.f), x);
	}

	Bank voice, synth;
	float rate = 0.f, shift = NAN, release = -1.f, rise = 0.f, fall = 0.f;
	uint32_t seed = 1;
};

/** The built-in carrier: a saw without aliasing (polyBLEP), ±5 V */
struct Saw {
	float phase = 0.f, open = 0.f;
	float process(float freq, bool gate, float dt) {
		const float d = std::min(std::max(freq * dt, 0.f), 0.45f);
		phase += d;
		phase -= std::floor(phase);
		float v = 2.f * phase - 1.f;
		if (phase < d) {
			const float t = phase / d;
			v -= t + t - t * t - 1.f;
		}
		else if (phase > 1.f - d) {
			const float t = (phase - 1.f) / d;
			v -= t * t + t + t + 1.f;
		}
		open += ((gate ? 1.f : 0.f) - open) * std::min(1.f, dt / (gate ? 0.004f : 0.06f));
		return 5.f * v * open;
	}
};

} // namespace vox
} // namespace jxmp
