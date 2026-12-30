/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-EQ: four bands in a row (low shelf or cut, two bells, high shelf or cut), stereo, and the curve they make. State
 * variable filters (Andrew Simper, "Solving the continuous SVF equations"): they stay stable and quiet while they are
 * moved. No Rack dependency.
 */

#pragma once

#include <algorithm>
#include <cmath>

namespace jxmp {
namespace eq {

struct Band {
	float hz, gain, q;  // Hz, dB, 0.2 .. 12
	bool cut;           // the outer two: everything beyond hz goes, 12 dB per octave
};

struct Settings {
	Band band[4] = {{100.f, 0.f, 0.7f, false}, {400.f, 0.f, 1.f, false}, {2500.f, 0.f, 1.f, false}, {8000.f, 0.f, 0.7f, false}};
	float level = 0.f;  // dB
};

/** A filter by its numbers: how fast (g), how damped (k), and how much of the input, band and low parts it lets out */
struct Shape {
	float g = 0.1f, k = 1.f, m0 = 1.f, m1 = 0.f, m2 = 0.f;
};

inline float pick(float v, float lo, float hi, float normal) {
	return std::isfinite(v) ? std::min(std::max(v, lo), hi) : normal;
}

inline Shape shapeOf(const Band& raw, int index, float fs) {
	const float hz = pick(raw.hz, 10.f, 0.45f * fs, 1000.f), gain = pick(raw.gain, -24.f, 24.f, 0.f), q = pick(raw.q, 0.1f, 20.f, 1.f);
	const float a = std::pow(10.f, gain / 40.f), t = std::tan(3.14159265f * hz / fs);
	Shape s;
	s.g = t;
	s.k = 1.f / q;
	if (index == 0 || index == 3) {
		if (raw.cut) {
			s.m0 = index == 0 ? 1.f : 0.f;
			s.m1 = index == 0 ? -s.k : 0.f;
			s.m2 = index == 0 ? -1.f : 1.f;
		}
		else if (index == 0) {
			s.g = t / std::sqrt(a);
			s.m1 = s.k * (a - 1.f);
			s.m2 = a * a - 1.f;
		}
		else {
			s.g = t * std::sqrt(a);
			s.m0 = a * a;
			s.m1 = s.k * (1.f - a) * a;
			s.m2 = 1.f - a * a;
		}
	}
	else {
		s.k = 1.f / (q * a);
		s.m1 = s.k * (a * a - 1.f);
	}
	return s;
}

/** How much a filter lifts `hz`, as a factor squared */
inline float power(const Shape& s, float hz, float fs) {
	const float w = std::tan(3.14159265f * std::min(hz, 0.499f * fs) / fs) / s.g;
	// low = 1 / d, band = jw / d with d = 1 - w² + jkw
	const float dr = 1.f - w * w, di = s.k * w;
	const float nr = s.m0 * dr + s.m2, ni = s.m0 * di + s.m1 * w;
	return (nr * nr + ni * ni) / std::max(dr * dr + di * di, 1e-20f);
}

inline float toDb(float power) {
	return 10.f * std::log10(std::max(power, 1e-12f));
}

/** The whole curve at `hz` in dB */
inline float curve(const Settings& s, float hz, float fs) {
	float p = 1.f;
	for (int i = 0; i < 4; ++i)
		p *= power(shapeOf(s.band[i], i, fs), hz, fs);
	return toDb(p) + s.level;
}

class Equalizer {
public:
	void setRate(float rate) {
		fs = rate;
		glide = 1.f - std::exp(-kStep / (0.008f * fs));
	}

	/** Where it should go; `now` = at once, else in about 30 ms */
	void set(const Settings& s, bool now) {
		for (int i = 0; i < 4; ++i)
			goal[i] = shapeOf(s.band[i], i, fs);
		goalLevel = std::pow(10.f, pick(s.level, -60.f, 24.f, 0.f) / 20.f);
		if (now) {
			for (int i = 0; i < 4; ++i)
				apply(filters[i], middle[i] = goal[i]);
			level = middleLevel = goalLevel;
		}
		moving = !now;
	}

	void process(float& left, float& right) {
		if (moving && ++count >= kStep) {
			count = 0;
			move();
		}
		float io[2] = {std::isfinite(left) ? left : 0.f, std::isfinite(right) ? right : 0.f};
		for (Filter& f : filters)
			for (int c = 0; c < 2; ++c) {
				const float v3 = io[c] - f.s2[c], v1 = f.a1 * f.s1[c] + f.a2 * v3, v2 = f.s2[c] + f.a2 * f.s1[c] + f.a3 * v3;
				f.s1[c] = 2.f * v1 - f.s1[c];
				f.s2[c] = 2.f * v2 - f.s2[c];
				io[c] = f.now.m0 * io[c] + f.now.m1 * v1 + f.now.m2 * v2;
			}
		left = io[0] * level;
		right = io[1] * level;
		if (!std::isfinite(left) || !std::isfinite(right)) {
			left = right = 0.f;
			for (Filter& f : filters)
				f.s1[0] = f.s1[1] = f.s2[0] = f.s2[1] = 0.f;
		}
	}

private:
	static constexpr int kStep = 2;
	struct Filter {
		Shape now;
		float a1 = 0.f, a2 = 0.f, a3 = 0.f, s1[2] = {}, s2[2] = {};
	};
	Filter filters[4];
	Shape goal[4], middle[4];
	float fs = 48000.f, glide = 0.01f, level = 1.f, goalLevel = 1.f, middleLevel = 1.f;
	int count = 0;
	bool moving = false;

	static void apply(Filter& f, const Shape& s) {
		f.now = s;
		f.a1 = 1.f / (1.f + s.g * (s.g + s.k));
		f.a2 = s.g * f.a1;
		f.a3 = s.g * f.a2;
	}
	/** Two glides in a row: it starts and ends softly, one alone starts with a corner */
	void move() {
		bool arrived = true;
		auto go = [&](float& v, float& middle, float to) {
			middle += (to - middle) * glide;
			v += (middle - v) * glide;
			if (std::fabs(to - v) < 1e-5f * std::max(1.f, std::fabs(to)) && std::fabs(to - middle) < 1e-5f * std::max(1.f, std::fabs(to)))
				v = middle = to;
			else
				arrived = false;
		};
		for (int i = 0; i < 4; ++i) {
			Shape s = filters[i].now;
			Shape& m = middle[i];
			go(s.g, m.g, goal[i].g);
			go(s.k, m.k, goal[i].k);
			go(s.m0, m.m0, goal[i].m0);
			go(s.m1, m.m1, goal[i].m1);
			go(s.m2, m.m2, goal[i].m2);
			apply(filters[i], s);
		}
		go(level, middleLevel, goalLevel);
		moving = !arrived;
	}
};

} // namespace eq
} // namespace jxmp
