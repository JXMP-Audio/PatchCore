/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-WAVE: a wavetable oscillator. Seven tables of 17 waves each, computed when first needed; every wave exists in
 * versions with fewer and fewer overtones, so nothing aliases at any pitch. No Rack dependency.
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

namespace jxmp {
namespace wave {

constexpr int kTables = 7, kFrames = 17, kSize = 2048, kMips = 10, kTop = 512;  // kTop: overtones of the richest version

inline const char* tableName(int t) {
	static const char* const names[kTables] = {"CLASSIC", "PULSE", "FILTER", "VOWEL", "ORGAN", "FM", "SYNC"};
	return names[t < 0 ? 0 : t >= kTables ? kTables - 1 : t];
}

inline void fft(std::vector<std::complex<float>>& a, bool inverse) {
	const int n = (int) a.size();
	for (int i = 1, j = 0; i < n; ++i) {
		int bit = n >> 1;
		for (; j & bit; bit >>= 1)
			j ^= bit;
		j ^= bit;
		if (i < j)
			std::swap(a[i], a[j]);
	}
	for (int len = 2; len <= n; len <<= 1) {
		std::vector<std::complex<float>> w(len / 2);
		for (int k = 0; k < len / 2; ++k)
			w[k] = std::polar(1.f, (inverse ? 2.f : -2.f) * float(M_PI) * k / len);
		for (int i = 0; i < n; i += len)
			for (int k = 0; k < len / 2; ++k) {
				const std::complex<float> u = a[i + k], v = a[i + k + len / 2] * w[k];
				a[i + k] = u + v;
				a[i + k + len / 2] = u - v;
			}
	}
}

struct Tables {
	std::vector<float> data;

	const float* wave(int table, int frame, int mip) const { return &data[(size_t) ((table * kFrames + frame) * kMips + mip) * kSize]; }

	static const Tables& get() {
		static const Tables t;
		return t;
	}

private:
	/** Overtone `n` of a wave: its sine part. `at` runs 0..1 through the table */
	static float overtone(int table, float at, int n) {
		const float pi = float(M_PI);
		switch (table) {
		case 0: {  // sine, triangle, saw, square
			const float sine = n == 1 ? 1.f : 0.f, tri = n & 1 ? ((n / 2) & 1 ? -0.81f : 0.81f) / (n * n) : 0.f, saw = 0.6f / n, square = n & 1 ? 1.1f / n : 0.f;
			const float p = at * 3.f;
			return p < 1.f ? sine + (tri - sine) * p : p < 2.f ? tri + (saw - tri) * (p - 1.f) : saw + (square - saw) * (p - 2.f);
		}
		case 2: {  // a saw behind a resonant filter that opens
			const float cut = std::pow(2.f, 0.5f + 7.f * at), x = n / cut;
			return 1.f / n / std::sqrt((1.f - x * x) * (1.f - x * x) + 0.12f * x * x);
		}
		case 3: {  // a voice: U O A E I, formants for a note around 130 Hz
			static const float f[5][3] = {{325, 700, 2530}, {450, 800, 2830}, {700, 1150, 2600}, {500, 1750, 2500}, {290, 2250, 3000}};
			static const float a[5][3] = {{1, .25f, .04f}, {1, .5f, .06f}, {1, .6f, .2f}, {1, .45f, .3f}, {1, .28f, .22f}};
			const float p = std::min(at * 4.f, 3.999f);
			const int i = (int) p;
			float v = 0.f;
			for (int k = 0; k < 3; ++k) {
				const float hz = f[i][k] * std::pow(f[i + 1][k] / f[i][k], p - i), amp = a[i][k] + (a[i + 1][k] - a[i][k]) * (p - i), wide = 60.f + 0.05f * hz;
				const float d = (n * 130.f - hz) / wide;
				v += amp / (1.f + d * d * 0.5f);
			}
			return v + 0.05f / n;
		}
		case 4: {  // drawbars pulled one after another: 8', 4', 2 2/3', 2', 1 1/3', 1'
			static const int bar[6] = {1, 2, 3, 4, 6, 8};
			for (int k = 0; k < 6; ++k)
				if (bar[k] == n)
					return (k ? 0.75f : 1.f) * std::max(0.f, std::min(1.f, at * 5.f - (k - 1)));
			return 0.f;
		}
		default:
			return 0.f * pi;
		}
	}
	/** Tables that are easier drawn than counted */
	static float drawn(int table, float at, float x) {
		const float tau = 2.f * float(M_PI);
		if (table == 1)  // a square that gets narrow
			return x < 0.5f - 0.46f * at ? 1.f : -1.f;
		if (table == 5)  // a sine bent by another one, an octave higher
			return std::sin(tau * x + 4.5f * at * std::sin(tau * 2.f * x));
		return std::sin(tau * x * (1.f + 7.f * at)) * (1.f - x);  // hard sync of a sine, faded so the ends meet
	}

	Tables() : data((size_t) kTables * kFrames * kMips * kSize) {
		std::vector<std::complex<float>> full(kSize), a(kSize);
		for (int t = 0; t < kTables; ++t)
			for (int f = 0; f < kFrames; ++f) {
				const float at = f / float(kFrames - 1);
				std::fill(full.begin(), full.end(), std::complex<float>());
				if (t == 1 || t >= 5) {
					for (int i = 0; i < kSize; ++i)
						full[i] = drawn(t, at, i / float(kSize)) / kSize;
					fft(full, false);
				}
				else
					for (int n = 1; n <= kTop; ++n)
						full[n] = std::complex<float>(0.f, -0.5f * overtone(t, at, n));
				float gain = 0.f;
				for (int m = 0; m < kMips; ++m) {
					std::fill(a.begin(), a.end(), std::complex<float>());
					const int top = kTop >> m;
					for (int n = 1; n <= top; ++n) {
						// The last few fade out: a sharp end would ring
						const float w = top > 8 ? std::min(1.f, (top - n + 1) / (0.25f * top)) : 1.f;
						a[n] = full[n] * w;
						a[kSize - n] = std::conj(a[n]);
					}
					fft(a, true);
					if (m == 0) {
						// All waves equally loud (3 V), peaks within 5.5 V
						float sum = 0.f, peak = 1e-9f;
						for (const std::complex<float>& v : a) {
							sum += v.real() * v.real();
							peak = std::max(peak, std::fabs(v.real()));
						}
						gain = std::min(3.f / std::sqrt(sum / kSize + 1e-12f), 5.5f / peak);
					}
					float* const out = &data[(size_t) ((t * kFrames + f) * kMips + m) * kSize];
					for (int i = 0; i < kSize; ++i)
						out[i] = a[i].real() * gain;
				}
			}
	}
};

struct Voice {
	float phase = 0.f, sub = 0.f;

	/** `at` 0..1 through the table, `low` 0..1 the sine an octave below */
	float process(const Tables& tables, int table, float freq, float at, float low, float dt) {
		const float d = std::min(std::max(freq * dt, 1e-7f), 0.45f);
		phase += d;
		phase -= std::floor(phase);
		sub += 0.5f * d;
		sub -= std::floor(sub);
		// The richest version whose overtones stay below the middle of the sample rate (a little over: too high to hear)
		const float need = std::max(0.f, std::min(kMips - 1.001f, std::log2(kTop * d / 0.52f) + 1.f));
		const int m = (int) need;
		const float mix = std::max(0.f, (need - m - 0.5f) * 2.f);
		const float p = std::max(0.f, std::min(1.f, at)) * (kFrames - 1);
		const int f = std::min((int) p, kFrames - 2);
		auto look = [&](int mip) {
			const float a = read(tables.wave(table, f, mip)), b = read(tables.wave(table, f + 1, mip));
			return a + (b - a) * (p - f);
		};
		float v = look(m);
		if (mix > 0.f)
			v += (look(m + 1) - v) * mix;
		return v + low * 4.f * std::sin(2.f * float(M_PI) * sub);
	}

private:
	float read(const float* w) const {
		const float x = phase * kSize;
		const int i = (int) x & (kSize - 1);
		const float t = x - std::floor(x);
		const float y0 = w[(i - 1) & (kSize - 1)], y1 = w[i], y2 = w[(i + 1) & (kSize - 1)], y3 = w[(i + 2) & (kSize - 1)];
		const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
		return ((c3 * t + c2) * t + c1) * t + y1;
	}
};

} // namespace wave
} // namespace jxmp
