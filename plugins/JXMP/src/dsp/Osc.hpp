/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once
#include <algorithm>
#include <cmath>

namespace jxmp {

/** Average of the analogue saw curve −expCurve over a cycle: 9 − 16.875·ln(5/3). The curve alone sits +0.38 above
 * zero (+1.9 V per voice at ±5 V), DC that a chord of unison voices piles up and a reverb then amplifies. */
constexpr float kAnalogSawMean = 0.37981760f;

/** The analogue saw of JX-OSC at x (0..1 within the ramp): Fundamental's exponential curve, centred on 0 V average.
 * OscillatorCore computes the same with SIMD. */
inline float analogSaw(float x) {
	return -(3.f + x * (-13.f + 5.f * x)) / (3.f + 2.f * x) - kAnalogSawMean;
}

inline float morph(float sin, float tri, float saw, float sqr, float m) {
	// NaN passes std::min/max unchanged and (int) NaN is a wild index: a NaN at MORPH crashed the app
	m = m >= 0.f ? std::min(m, 3.f) : 0.f;
	const float v[4] = {sin, tri, saw, sqr};
	const int i = std::min((int) m, 2);
	const float f = m - i;
	return v[i] + (v[i + 1] - v[i]) * f;
}

inline int unisonOffsets(int n, float cents, float* out) {
	n = std::min(std::max(n, 1), 7);
	if (n == 1) {
		out[0] = 0.f;
		return 1;
	}
	for (int i = 0; i < n; ++i)
		out[i] = cents * (2.f * i / (n - 1) - 1.f);
	return n;
}

/** Linear FM per the FM equation f(t) = f0 + Δf·m(t), with the deviation Δf = f0·m proportional to the carrier
 * (m = FM knob × FM volts; at C4 that is the old 261.6 Hz per volt). Through-zero: the result may be negative and the
 * oscillator then runs backwards, so the average frequency stays f0 at any index (Chowning 1973). Δf ∝ f0 keeps the
 * index Δf/fm, i.e. the timbre, the same on every key when the modulator tracks the keyboard too. Works on float_4. */
template <typename T>
T linearFm(T f0, T m) {
	return f0 * (1.f + m);
}

/** AC coupling (10 Hz) of the FM input in LIN mode. A modulator that is itself modulated, or feedback, gives a sine with
 * DC in it, and linearFm would turn that DC into a wrong pitch (up to several semitones). Without DC the average
 * frequency is f0 again, so the note is in tune a few tens of ms after it starts. */
struct FmCoupling {
	float dc = 0.f;
	float process(float v, float sampleTime) {
		dc += (v - dc) * std::min(1.f, 2.f * 3.14159265f * 10.f * sampleTime);
		return v - dc;
	}
};

/** SOFT sync: the wave restarts like with HARD, but the jump this makes is taken back as an offset that fades to 0 over
 * kSeconds, so there is no click. One lane, the four waves of the oscillator. */
struct SyncFade {
	static constexpr float kSeconds = 0.002f;
	float jump[4] = {};
	float t = 1.f;  // 0 at the restart, 1 = faded

	bool active() const {
		return t < 1.f;
	}
	float offset(int w) const {
		return t < 1.f ? jump[w] * (1.f - t * t * (3.f - 2.f * t)) : 0.f;
	}
	/** The waves as they would be without / with the restart */
	void start(const float* before, const float* after) {
		for (int w = 0; w < 4; ++w)
			jump[w] = before[w] + offset(w) - after[w];
		t = 0.f;
	}
	/** One sample on, `inc` = its share of the fade */
	void step(float inc) {
		t = std::min(1.f, t + inc);
	}
};

/** Two samples at twice the rate into one: a half-band filter of two allpass chains (about 70 dB down above 25 kHz at
 * 48 kHz, flat to 20 kHz). Only 1.4 samples late, so FM chains and feedback keep their sound. */
template <typename T>
struct HalfBand {
	T xa = T(0.f), xb = T(0.f);
	T ya[4] = {T(0.f), T(0.f), T(0.f), T(0.f)}, yb[4] = {T(0.f), T(0.f), T(0.f), T(0.f)};

	/** `earlier`, `later`: the two samples in their order */
	T process(T earlier, T later) {
		static const float a[4] = {0.0771150798f, 0.4820706251f, 0.7968204713f, 0.9412514277f};
		static const float b[4] = {0.2659685265f, 0.6651041533f, 0.8841015086f, 0.9820054142f};
		return (chain(a, later, xa, ya) + chain(b, earlier, xb, yb)) * T(0.5f);
	}

private:
	static T chain(const float* c, T x, T& last, T* y) {
		T before = last;
		last = x;
		for (int k = 0; k < 4; ++k) {
			const T out = T(c[k]) * (x - y[k]) + before;
			before = y[k];
			y[k] = out;
			x = out;
		}
		return x;
	}
};

/** Square sub-oscillator from the main phase: flips on every main phase wrap (÷2), every second wrap for ÷4.
 * A wrap backwards (through-zero FM, soft sync) undoes one, so the sub stays in step with the main phase. */
struct SubDivider {
	float lastPhase = 0.f;
	int count = 0;  // 0..3
	float process(float phase, int octaves) {
		// A wrap is a jump by most of a cycle; ordinary steps (also backwards) are small
		if (phase < lastPhase - 0.5f)
			count = (count + 1) & 3;
		else if (phase > lastPhase + 0.5f)
			count = (count + 3) & 3;
		lastPhase = phase;
		const int div = octaves >= 2 ? 2 : 1;
		return ((count / div) & 1) ? -1.f : 1.f;
	}
};

} // namespace jxmp
