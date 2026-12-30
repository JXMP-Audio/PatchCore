/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-STR building blocks: a plucked string (Karplus-Strong loop: a delay line one period long with a filter in it) and
 * the wooden box under it. No oscillator: a short burst of noise goes round and round and becomes a tone.
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace jxmp {

struct StringVoice {
	struct Settings {
		float decay = 4.f;      // seconds to fall by 60 dB
		float bright = 0.6f;    // 0..1
		float position = 0.2f;  // where it is plucked: 0 = at the bridge, 0.5 = in the middle
		float hard = 0.5f;      // 0 = finger, 1 = pick
		float damp = 0.15f;     // like decay, after the key is let go
	};

	/** Peak of the loudest pluck about ±5..8 V */
	static constexpr float kLevel = 2.2f;
	/** How much of the pluck is noise */
	static constexpr float kNoise = 0.35f;

	void init(float sampleRate) {
		fs = sampleRate;
		// Down to 16 Hz; all memory here, none in the audio thread
		loop.assign((size_t) (fs / 16.f) + 8, 0.f);
		burst.assign(loop.size(), 0.f);
		w = 0;
		low = 0.f;
		left = 0;
		lastHz = -1.f;
		quiet = 0;
		grip = 1.f;
		fade = 0.f;
	}

	bool idle() const {
		return left == 0 && quiet > (int) loop.size();
	}

	/** `velocity` 0..1 */
	void pluck(float hz, float velocity, const Settings& set) {
		const Settings s = clean(set);
		hz = cleanHz(hz);
		velocity = velocity >= 0.f ? std::min(velocity, 1.f) : 0.8f;
		const int n = std::min(std::max((int) (fs / hz), 2), (int) burst.size() - 1);
		// The kick, one period long: an edge (the string let go) with some noise (the skin or the pick sliding off it), dull
		// from a finger, sharp from a pick or a hard hit. Two rounds of the filter, so it closes on itself
		const float cut = 300.f * std::pow(40.f, std::min(1.f, s.hard * 0.7f + velocity * 0.3f));
		const float k = 1.f - std::exp(-2.f * float(M_PI) * cut / fs);
		const uint32_t start = seed;
		// A saw: minus itself shifted it is the pulse of a real plucked string, always with the same body
		const float edge = 1.f - kNoise, rough = kNoise * 1.2f;
		float y = 0.f;
		for (int round = 0; round < 2; ++round) {
			seed = start;
			for (int i = 0; i < n; ++i) {
				seed = seed * 1664525u + 1013904223u;
				y += (((float) (seed >> 8) / 8388608.f - 1.f) * rough + (1.f - 2.f * i / n) * edge - y) * k;
				if (round)
					burst[i] = y;
			}
		}
		// A harmonic with a node at the plucked place is missing: the burst minus itself, shifted by that part of the string
		const int d = std::min(std::max((int) (n * s.position + 0.5f), 1), n - 1);
		shift = d;
		length = n;
		double power = 0.;
		for (int i = 0; i < n; ++i) {
			const float e = burst[i] - burst[(i + n - d) % n];
			power += (double) e * e / n;
		}
		gain = kLevel * velocity * (0.25f + 0.75f * velocity) / std::sqrt(std::max((float) power, 1e-9f));
		left = n;
		quiet = 0;
		fade = 0.f;
		lastHz = -1.f;  // the new length at once: a fade would eat the pluck
	}

	/** One sample. `held` = the key is down, `in` = a sound that drives the string (V) */
	float process(float hz, bool held, const Settings& set, float in) {
		if (!std::isfinite(in))
			in = 0.f;
		if (in != 0.f)
			quiet = 0;
		if (idle())
			return 0.f;
		// The hand comes down on the string in about 20 ms, not at once: a sudden change would click
		const float want = held ? 0.f : 1.f;
		const bool moving = grip != want;
		if (moving)
			grip = held ? 0.f : std::min(1.f, grip + 50.f / fs);
		if (hz != lastHz || moving || set.decay != last.decay || set.bright != last.bright || set.damp != last.damp) {
			// Another note on a ringing string: the old length fades into the new one in 8 ms, a jump would click
			if (lastHz > 0.f && std::fabs(hz - lastHz) > 0.003f * lastHz) {
				std::copy(c, c + 4, was);
				wasWhole = whole;
				fade = 1.f;
			}
			tune(hz, set);
		}

		float out = read(whole, c);
		if (fade > 0.f) {
			out += (read(wasWhole, was) - out) * fade * fade * (3.f - 2.f * fade);
			fade -= 125.f / fs;
		}
		low = out * (1.f - a) + low * a;
		float e = in * drive;
		float back = feedback;
		if (left > 0) {
			const int i = length - left;
			e += gain * (burst[i] - burst[(i + length - shift) % length]);
			// The finger stops half of what still rings
			back *= 1.f - 0.5f * std::sin(float(M_PI) * (i + 0.5f) / length);
			--left;
		}
		float v = limit(back * low + e);
		if (!std::isfinite(v))
			v = low = 0.f;
		loop[w] = v;
		w = w + 1 < loop.size() ? w + 1 : 0;
		quiet = std::fabs(out) < 1e-4f ? quiet + 1 : 0;
		return std::isfinite(out) ? out : 0.f;
	}

	uint32_t seed = 1;

private:
	std::vector<float> loop, burst;
	size_t w = 0;
	float fs = 48000.f, low = 0.f, gain = 0.f;
	int left = 0, length = 2, shift = 1, quiet = 0;
	// Worked out again only when something moves
	Settings last;
	float lastHz = -1.f;
	float grip = 1.f;  // 0 = the key is down, 1 = damped
	float a = 0.f, feedback = 0.f, drive = 0.f, c[4] = {};
	int whole = 2;
	// The length before the last change of note, fading out
	float was[4] = {}, fade = 0.f;
	int wasWhole = 2;

	static float pick(float v, float lo, float hi, float normal) {
		return std::isfinite(v) ? std::min(std::max(v, lo), hi) : normal;
	}
	static Settings clean(const Settings& s) {
		Settings r;
		r.decay = pick(s.decay, 0.02f, 60.f, r.decay);
		r.bright = pick(s.bright, 0.f, 1.f, r.bright);
		r.position = pick(s.position, 0.01f, 0.5f, r.position);
		r.hard = pick(s.hard, 0.f, 1.f, r.hard);
		r.damp = pick(s.damp, 0.01f, 60.f, r.damp);
		return r;
	}
	float cleanHz(float hz) const {
		return pick(hz, 17.f, fs * 0.2f, 261.63f);
	}
	float tap(int k) const {
		return loop[w >= (size_t) k ? w - k : w + loop.size() - k];
	}
	/** The loop between its samples, `k` samples and a bit ago (third-order Lagrange) */
	float read(int k, const float* g) const {
		return g[0] * tap(k - 1) + g[1] * tap(k) + g[2] * tap(k + 1) + g[3] * tap(k + 2);
	}
	/** Linear up to ±8 V, never over ±12 */
	static float limit(float x) {
		const float m = std::fabs(x);
		if (!(m > 8.f))
			return x;
		const float y = 8.f + 4.f * std::tanh((m - 8.f) / 4.f);
		return x < 0.f ? -y : y;
	}

	void tune(float rawHz, const Settings& set) {
		lastHz = rawHz;
		last = set;
		const Settings s = clean(set);
		const float hz = cleanHz(rawHz);
		const float om = 2.f * float(M_PI) * hz / fs;
		// The filter that lets the overtones at 2 kHz die in this many seconds, whatever the note and the sample rate
		const float over = 0.12f * std::pow(80.f, s.bright) * (1.f - 0.85f * grip);
		const float perRound = std::min(13.8f / (over * hz), 12.f);
		const float q = (std::exp(perRound) - 1.f) / (2.f - 2.f * std::cos(2.f * float(M_PI) * 2000.f / fs));
		a = q > 1e-4f ? std::min((2.f * q + 1.f - std::sqrt(4.f * q + 1.f)) / (2.f * q), 0.97f) : 0.f;
		const float re = 1.f - a * std::cos(om), im = a * std::sin(om);
		const float loss = (1.f - a) / std::sqrt(re * re + im * im);
		const float seconds = 1.f / ((1.f - grip) / s.decay + grip / std::min(s.decay, s.damp));
		feedback = std::min(std::pow(10.f, -3.f / (hz * seconds)) / loss, 0.99995f);
		// The longer it rings, the more a steady sound builds up: driven that much less
		drive = 0.7f * std::sqrt(1.f - feedback * feedback) + 0.02f;
		// The filter is late by its phase delay; the line is shorter by just that much, so the note is in tune
		const float d = std::min(std::max(fs / hz - std::atan2(im, re) / om, 2.f), (float) loop.size() - 4.f);
		whole = (int) d;
		const float x = d - whole;
		c[0] = -x * (x - 1.f) * (x - 2.f) / 6.f;
		c[1] = (x + 1.f) * (x - 1.f) * (x - 2.f) / 2.f;
		c[2] = -(x + 1.f) * x * (x - 2.f) / 2.f;
		c[3] = (x + 1.f) * x * (x - 1.f) / 6.f;
	}
};

/** The wooden box: three resonances (air, top, back) mixed under the strings, `amount` 0..1 */
struct StringBody {
	float process(float x, float amount, float fs) {
		if (fs != rate)
			setRate(fs);
		if (!std::isfinite(x))
			x = 0.f;
		static const float level[3] = {0.6f, 0.6f, 0.5f};
		float o = 0.f;
		for (int i = 0; i < 3; ++i) {
			const float y = b0[i] * x + z[i][0];
			z[i][0] = -a1[i] * y + z[i][1];
			z[i][1] = -b0[i] * x - a2[i] * y;
			o += level[i] * y;
		}
		return x * (1.f - 0.35f * amount) + 1.6f * amount * o;
	}

private:
	float rate = 0.f, z[3][2] = {}, b0[3] = {}, a1[3] = {}, a2[3] = {};
	void setRate(float fs) {
		static const float hz[3] = {105.f, 215.f, 410.f}, q[3] = {3.f, 4.f, 5.f};
		rate = fs;
		for (int i = 0; i < 3; ++i) {
			const float om = 2.f * float(M_PI) * hz[i] / fs, al = std::sin(om) / (2.f * q[i]), n = 1.f / (1.f + al);
			b0[i] = al * n;
			a1[i] = -2.f * std::cos(om) * n;
			a2[i] = (1.f - al) * n;
			z[i][0] = z[i][1] = 0.f;
		}
	}
};

} // namespace jxmp
