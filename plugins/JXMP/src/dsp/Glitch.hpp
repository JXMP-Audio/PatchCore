/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-GLITCH: cuts the sound into slices on the beat and plays some of them wrong: stuttered, backwards, at half speed
 * or cut short. What happens where is a pattern that can repeat every bar. No Rack dependency.
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace jxmp {
namespace glitch {

enum Action { PLAIN, REPEAT, REVERSE, SLOW, CUT };

struct Settings {
	float chance = 0.4f;                    // 0..1: how many slices are touched
	float weight[4] = {1.f, 0.5f, 0.5f, 0.5f};  // REPEAT, REVERSE, SLOW, CUT
	int size = 2;                           // sixteenths in a slice
	int pattern = 16;                       // sixteenths until it repeats, 0 = never
	uint32_t seed = 1;
	float mix = 1.f;
};

inline uint32_t scramble(uint32_t x) {
	x ^= x >> 16;
	x *= 0x7feb352d;
	x ^= x >> 15;
	x *= 0x846ca68b;
	return x ^ (x >> 16);
}

/** What happens to slice `n`: always the same for the same settings, so the window can show it ahead */
inline Action action(const Settings& s, int64_t n) {
	if (s.pattern > 0) {
		const int64_t round = std::max(1, s.pattern / s.size);
		n = ((n % round) + round) % round;
	}
	const uint32_t h = scramble((uint32_t) n * 2654435761u + s.seed * 7919u);
	if ((h & 0xffff) / 65536.f >= s.chance)
		return PLAIN;
	const float sum = s.weight[0] + s.weight[1] + s.weight[2] + s.weight[3];
	if (sum <= 1e-4f)
		return PLAIN;
	float at = (h >> 16) / 65536.f * sum;
	for (int k = 0; k < 4; ++k) {
		if (at < s.weight[k])
			return (Action) (k + 1);
		at -= s.weight[k];
	}
	return PLAIN;
}
/** Into how many pieces a stutter cuts its slice */
inline int pieces(const Settings& s, int64_t n) { return scramble((uint32_t) (n * 31 + s.seed)) & 1 ? 4 : 2; }

struct Glitch {
	/** The slice that plays now, for the window */
	int64_t slice = 0;
	Action now = PLAIN;

	void setSampleRate(float fs) {
		if (fs == rate)
			return;
		rate = fs;
		size = (int) (fs * 10.f);
		buf[0].assign(size, 0.f);
		buf[1].assign(size, 0.f);
		written = 0;
		cur = prev = Reader();
		fade = 1.f;
	}

	/** place: the time in sixteenths since the start; step: samples in a sixteenth */
	void process(float inL, float inR, double place, double step, const Settings& s, float* outL, float* outR) {
		const float in[2] = {std::isfinite(inL) ? inL : 0.f, std::isfinite(inR) ? inR : 0.f};
		const int64_t w = written++;
		buf[0][w % size] = in[0];
		buf[1][w % size] = in[1];

		const int64_t n = (int64_t) std::floor(place / s.size + 1e-7);
		step = std::max(64., std::min(step, size / 2.2 / std::max(1, s.size)));
		if (n != slice || !started) {
			started = true;
			slice = n;
			now = action(s, n);
			start = w;
			length = step * s.size;
			piece = now == REPEAT ? length / pieces(s, n) : length;
			round = 0;
			Reader r;
			r.at = (double) w;
			if (now == REVERSE) {
				r.at = (double) w - 1.;
				r.by = -1.;
				if (r.at < length)
					r.gain = 0.f;  // nothing recorded yet
			}
			else if (now == SLOW)
				r.by = 0.5;
			go(r);
		}
		else {
			const double t = (double) (w - start);
			// The clock has stopped (or become much slower): back to the live sound, or a stutter would go on for ten seconds
			if (now != PLAIN && t >= length * 1.25) {
				now = PLAIN;
				Reader r;
				r.at = (double) w;
				go(r);
			}
			if (now == REPEAT && t >= piece * (round + 1)) {
				++round;
				Reader r;
				r.at = (double) start + (t - piece * round);
				go(r);
			}
			if (now == CUT && round == 0 && t >= length * 0.5) {
				round = 1;
				Reader r = cur;
				r.gain = 0.f;
				go(r);
			}
		}
		fade = std::min(1.f, fade + 1.f / (0.004f * rate));
		const float up = 0.5f - 0.5f * std::cos(fade * float(M_PI));
		float* const out[2] = {outL, outR};
		mix += (s.mix - mix) * std::min(1.f, 100.f / rate);
		for (int c = 0; c < 2; ++c) {
			const float wet = read(c, cur, w) * up + (fade < 1.f ? read(c, prev, w) * (1.f - up) : 0.f);
			*out[c] = in[c] + (wet - in[c]) * mix;
		}
		cur.at += cur.by;
		prev.at += prev.by;
	}

private:
	struct Reader {
		double at = 0., by = 1.;
		float gain = 1.f;
	};
	void go(const Reader& r) {
		// The head already sounds there (a plain slice after a plain one): nothing to fade
		if (started && r.by == cur.by && r.gain == cur.gain && std::fabs(r.at - cur.at) < 0.5 && fade >= 1.f) {
			cur = r;
			return;
		}
		prev = cur;
		cur = r;
		fade = 0.f;
	}
	float read(int c, const Reader& r, int64_t w) const {
		if (r.gain <= 0.f)
			return 0.f;
		const double p = std::max(0., std::min(r.at, (double) w));
		const int64_t i = (int64_t) p;
		const float t = (float) (p - i);
		auto y = [&](int64_t k) { return buf[c][std::max<int64_t>(0, std::min(k, w)) % size]; };
		if (t == 0.f)
			return y(i) * r.gain;
		const float y0 = y(i - 1), y1 = y(i), y2 = y(i + 1), y3 = y(i + 2);
		const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
		return (((c3 * t + c2) * t + c1) * t + y1) * r.gain;
	}

	std::vector<float> buf[2];
	int size = 1, round = 0;
	int64_t written = 0, start = 0;
	double length = 1., piece = 1.;
	Reader cur, prev;
	float rate = 0.f, fade = 1.f, mix = 1.f;
	bool started = false;
};

} // namespace glitch
} // namespace jxmp
