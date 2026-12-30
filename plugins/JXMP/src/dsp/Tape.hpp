/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-TAPE: an old tape machine. The speed sways (wow, flutter), the tape saturates, its top end wears off, it hisses,
 * and the motor can be stopped: the sound slows down to nothing and winds up again. No Rack dependency.
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace jxmp {
namespace tape {

struct Settings {
	float drive = 0.3f, wow = 0.2f, flutter = 0.2f, age = 0.3f, hiss = 0.f;  // 0..1
	bool stop = false;
	float stopTime = 1.f, startTime = 0.4f;  // s
};

struct Machine {
	/** How fast the reels turn, 1 = normal */
	float speed() const { return run; }

	void setSampleRate(float fs) {
		if (fs == rate)
			return;
		rate = fs;
		size = (int) (fs * 5.2f) + 8;
		for (Side& s : sides) {
			s = Side();
			s.buf.assign(size, 0.f);
		}
		write = 0;
		run = 1.f;
		extra = 0.;
	}

	void process(float inL, float inR, const Settings& set, float* outL, float* outR) {
		const float dt = 1.f / rate;
		// The motor. A slower tape falls behind (extra grows). Winding up plays on from there and at full speed the sound
		// goes over to what is coming in now; from a standstill it starts at now.
		if (set.stop)
			run = std::max(0.f, run - dt / std::max(set.stopTime, 0.02f));
		else if (run < 1.f) {
			if (run <= 0.f)
				extra = 0.;
			run = std::min(1.f, run + dt / std::max(set.startTime, 0.02f));
			if (run >= 1.f) {
				old = extra;
				extra = 0.;
				fade = 0.f;
			}
		}
		extra = std::min(extra + (1. - run), size - (kBase + 0.02) * rate - 200.);
		fade = std::min(1.f, fade + dt / 0.04f);
		// The speed sways: two slow waves and a random walk, and a fast one. Kept as the place on the tape, in seconds
		wowPhase += 0.55f * dt;
		wowPhase -= std::floor(wowPhase);
		flutterPhase += 7.3f * dt;
		flutterPhase -= std::floor(flutterPhase);
		if (--walkLeft <= 0) {
			walkLeft = (int) (0.35f * rate);
			walkTo = random();
		}
		walk1 += (walkTo - walk1) * dt * 4.f;
		walk2 += (walk1 - walk2) * dt * 4.f;
		const float tau = 2.f * float(M_PI);
		const float sway = std::pow(set.wow, 1.5f) * 0.0062f * (0.75f * std::sin(tau * wowPhase) + 0.9f * walk2)
		                 + std::pow(set.flutter, 1.5f) * 0.0002f * (std::sin(tau * flutterPhase) + 0.5f * std::sin(tau * 2.f * flutterPhase + 1.f));
		// More wow needs more room behind the head; without it the delay stays at 4 ms
		const float room = std::pow(set.wow, 1.5f) * 0.0062f * 1.65f;
		smooth += (sway + room - smooth) * std::min(1.f, dt * 60.f);
		const double delay = (kBase + smooth) * rate + extra;

		if (set.age != age || set.drive != drive) {
			age = set.age;
			drive = set.drive;
			top = 1.f - std::exp(-tau * 19000.f * std::pow(0.07f, age) * dt);
			low = 1.f - std::exp(-tau * (12.f + 70.f * age * age) * dt);
			bump = 1.f - std::exp(-tau * 95.f * dt);
			push = 0.25f * std::pow(32.f, drive);  // into the curve
			back = (1.f + 0.85f * drive) / (push * (0.35f + 0.65f / (1.f + 0.9f * push)));  // about as loud as before
		}
		const float in[2] = {inL, inR};
		float out[2];
		const float loud = std::min(1.f, run * 8.f), hiss = set.hiss * set.hiss * 0.8f * run;
		for (int c = 0; c < 2; ++c) {
			Side& s = sides[c];
			const float x = std::isfinite(in[c]) ? std::max(-24.f, std::min(24.f, in[c])) : 0.f;
			s.buf[write] = s.curve(x * 0.2f * push) * 5.f * back;
			float v = read(s.buf, delay);
			if (fade < 1.f)
				v = v * fade + read(s.buf, (kBase + smooth) * rate + old) * (1.f - fade);
			const float n = random();
			s.noise += (n - s.noise) * 0.35f;
			v = v * loud + s.noise * hiss;
			// Worn top (two poles), the bass bump of the head, no rumble
			s.lp1 += (v - s.lp1) * top;
			s.lp2 += (s.lp1 - s.lp2) * top;
			s.bass += (s.lp2 - s.bass) * bump;
			v = s.lp2 + s.bass * (0.12f + 0.25f * age);
			s.dc += (v - s.dc) * low;
			out[c] = v - s.dc;
		}
		if (++write >= size)
			write = 0;
		*outL = out[0];
		*outR = out[1];
	}

private:
	static constexpr float kBase = 0.004f;
	struct Side {
		std::vector<float> buf;
		float lp1 = 0.f, lp2 = 0.f, bass = 0.f, dc = 0.f, noise = 0.f, last = 0.f, lastF = 0.f;
		/** tanh, averaged between two samples so it adds no aliases */
		float curve(float x) {
			const float a = std::fabs(x), f = a + std::log1p(std::exp(-2.f * a)) - 0.69314718f, d = x - last;
			const float y = std::fabs(d) > 1e-3f ? (f - lastF) / d : std::tanh(0.5f * (x + last));
			last = x;
			lastF = f;
			return y;
		}
	};
	float read(const std::vector<float>& b, double delay) const {
		double p = write - std::max(delay, 2.);
		while (p < 0.)
			p += size;
		const int i = (int) p;
		const float t = (float) (p - i);
		const float y0 = b[(i + size - 1) % size], y1 = b[i % size], y2 = b[(i + 1) % size], y3 = b[(i + 2) % size];
		const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
		return ((c3 * t + c2) * t + c1) * t + y1;
	}
	float random() {
		seed = seed * 1664525u + 1013904223u;
		return (int32_t) seed * (1.f / 2147483648.f);
	}

	Side sides[2];
	int size = 0, write = 0, walkLeft = 0;
	float rate = 0.f, run = 1.f, fade = 1.f, wowPhase = 0.f, flutterPhase = 0.f, walkTo = 0.f, walk1 = 0.f, walk2 = 0.f, smooth = 0.f;
	float age = -1.f, drive = -1.f, top = 1.f, low = 0.f, bump = 0.f, push = 1.f, back = 1.f;
	double extra = 0., old = 0.;
	uint32_t seed = 12345;
};

} // namespace tape
} // namespace jxmp
