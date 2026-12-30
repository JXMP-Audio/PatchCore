/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-FLD and JX-RNG building blocks: a triangle wavefolder with symmetry, a ring modulator with dry/wet (both
 * also 4× oversampled), and
 * the logic and stepping of JX-LGC and JX-SW. No Rack dependency, tested in tests/test_shapers.cpp.
 */

#pragma once

#include <algorithm>
#include <cmath>

namespace jxmp {
namespace shapers {

/**
 * Wavefolder: the input (±5 V nominal) is amplified by 1 … 10 (FOLD 0 … 1), shifted by SYMMETRY (−1 … 1) and
 * folded back whenever it leaves ±5 V, so it stays within ±5 V and gains harmonics.
 */
inline float fold(float x, float amount, float symmetry) {
	float v = x / 5.f * (1.f + 9.f * std::min(std::max(amount, 0.f), 1.f)) + symmetry;
	// Triangle reflection into -1..1
	v = std::fmod(v + 1.f, 4.f);
	if (v < 0.f)
		v += 4.f;
	v = v < 2.f ? v - 1.f : 3.f - v;
	return 5.f * v;
}

/** 4× oversampling: windowed-sinc FIR (96 taps, Blackman, lowpass at 0.45 of the base rate; flat to 15 kHz, −4 dB
 * at 20 kHz) up and down. 96 taps, not 48: a ring product just above Nyquist (28 kHz) kept only 28 dB down. About 24
 * samples of delay in total. Nonlinear stages (folding, multiplying) run at 4× inside, so the harmonics they make
 * above the audio band are filtered out instead of folding back as tones off the pitch. */
struct Oversampler4 {
	static constexpr int kOver = 4, kTaps = 96, kPerPhase = kTaps / kOver;

	struct Taps {
		float h[kTaps];
		/** The same filter split for the way up, oldest sample first (zero-stuffing loses ×4: given back here) */
		float up[kOver][kPerPhase];
		Taps() {
			double sum = 0.0;
			for (int i = 0; i < kTaps; ++i) {
				const double n = i - (kTaps - 1) / 2.0, x = n / kOver * 0.9, pi = 3.14159265358979;
				const double sinc = std::fabs(x) < 1e-12 ? 1.0 : std::sin(pi * x) / (pi * x);
				const double w = 0.42 - 0.5 * std::cos(2 * pi * i / (kTaps - 1)) + 0.08 * std::cos(4 * pi * i / (kTaps - 1));
				h[i] = (float) (sinc * w);
				sum += h[i];
			}
			for (float& v : h)
				v = (float) (v / sum);
			for (int p = 0; p < kOver; ++p)
				for (int j = 0; j < kPerPhase; ++j)
					up[p][kPerPhase - 1 - j] = h[p + kOver * j] * (float) kOver;
		}
	};
	/** Made once (thread-safe), unity gain at DC */
	static const Taps& taps() {
		static const Taps t;
		return t;
	}

	/** The last N samples, always in one piece (each is kept twice), so the filters run over plain memory */
	template <int N>
	struct History {
		float kept[2 * N] = {};
		int pos = 0;
		void push(float x) {
			kept[pos] = kept[pos + N] = std::isfinite(x) ? x : 0.f;
			pos = pos + 1 < N ? pos + 1 : 0;
		}
		/** Oldest first */
		const float* data() const { return kept + pos; }
	};

	/** Four sums side by side: the compiler makes them one vector, with or without -ffast-math */
	template <int N>
	static float dot(const float* a, const float* b) {
		float s[4] = {};
		for (int i = 0; i < N; i += 4)
			for (int k = 0; k < 4; ++k)
				s[k] += a[i + k] * b[i + k];
		return (s[0] + s[2]) + (s[1] + s[3]);
	}

	/** One base-rate input → 4 samples at the high rate */
	struct Up {
		History<kPerPhase> in;
		void process(float x, float out[kOver]) {
			const Taps& t = taps();
			in.push(x);
			for (int p = 0; p < kOver; ++p)
				out[p] = dot<kPerPhase>(t.up[p], in.data());
		}
	};

	/** 4 high-rate samples → one base-rate output (only the sample kept is filtered) */
	struct Down {
		History<kTaps> buf;
		float process(const float in[kOver]) {
			for (int p = 0; p < kOver; ++p)
				buf.push(in[p]);
			return dot<kTaps>(taps().h, buf.data());  // the filter is symmetric
		}
	};

	/** Nothing has changed for longer than the filters remember: the last output stays, no need to work it out */
	struct Rest {
		float last[3] = {NAN, NAN, NAN};
		int still = 0;
		bool resting(float a, float b, float c) {
			const bool same = a == last[0] && b == last[1] && c == last[2];
			last[0] = a;
			last[1] = b;
			last[2] = c;
			still = same ? std::min(still + 1, 2 * kPerPhase + 2) : 0;
			return still == 2 * kPerPhase + 2;
		}
	};
};

/**
 * The wavefolder as JX-FLD runs it: 4× oversampled with first-order antiderivative anti-aliasing of the fold. The
 * plain fold left aliases only 16 dB below the harmonics for a 1.5 kHz note; this keeps them more than 50 dB down.
 * One per polyphony channel.
 */
struct Folder {
	Oversampler4::Up up;
	Oversampler4::Down down;
	Oversampler4::Rest rest;
	double lastV = 0.0;
	float out = 0.f;
	bool started = false;

	/** Where `v` is within one turn of the triangle, 0..4 */
	static double turn(double v) {
		const double t = (v + 1.0) * 0.25;
		return 4.0 * (t - std::floor(t));
	}
	/** The triangle fold of `v` (−1 … 1) and its antiderivative (periodic, continuous) */
	static double tri(double v) {
		const double t = turn(v);
		return t < 2.0 ? t - 1.0 : 3.0 - t;
	}
	static double triIntegral(double v) {
		const double t = turn(v);
		return t < 2.0 ? 0.5 * (t - 1.0) * (t - 1.0) - 0.5 : 0.5 - 0.5 * (t - 3.0) * (t - 3.0);
	}

	/** Same arguments as fold() */
	float process(float x, float amount, float symmetry) {
		if (rest.resting(x, amount, symmetry))
			return out;
		const double gain = (1.0 + 9.0 * std::min(std::max(amount, 0.f), 1.f)) / 5.0;
		const double sym = std::isfinite(symmetry) ? symmetry : 0.f;
		float hi[Oversampler4::kOver];
		up.process(x, hi);
		for (float& u : hi) {
			const double v = u * gain + sym;
			double y;
			if (!started) {
				y = tri(v);
				started = true;
			}
			else if (std::fabs(v - lastV) > 1e-6)
				y = (triIntegral(v) - triIntegral(lastV)) / (v - lastV);
			else
				y = tri(0.5 * (v + lastV));
			lastV = v;
			u = (float) (5.0 * y);
		}
		return out = down.process(hi);
	}
};

/** Ring modulator: the product, scaled so two 5 V signals give 5 V; MIX 0 = A dry, 1 = the product */
inline float ring(float a, float b, float mix) {
	mix = std::min(std::max(mix, 0.f), 1.f);
	return a * (1.f - mix) + (a * b / 5.f) * mix;
}

/** The ring modulator as JX-RNG runs it: 4× oversampled. The product holds the sum of the two frequencies, which for
 * high notes lies above the Nyquist frequency and came back as a tone off the pitch as loud as the rest. One per
 * polyphony channel. */
struct RingMod {
	Oversampler4::Up upA, upB;
	Oversampler4::Down down;
	Oversampler4::Rest rest;
	float out = 0.f;

	float process(float a, float b, float mix) {
		if (rest.resting(a, b, mix))
			return out;
		float ha[Oversampler4::kOver], hb[Oversampler4::kOver];
		upA.process(a, ha);
		upB.process(b, hb);
		for (int p = 0; p < Oversampler4::kOver; ++p)
			ha[p] = ring(ha[p], hb[p], mix);
		return out = down.process(ha);
	}
};

/** Gate logic of JX-LGC (high above 1 V) */
struct Gates {
	bool a, b;
	bool andGate() const { return a && b; }
	bool orGate() const { return a || b; }
	bool xorGate() const { return a != b; }
};

/** Sequential switch of JX-SW: steps 0 … length-1 on each clock, back to 0 on reset */
struct Stepper {
	int step = 0;
	/** After a start or a RESET the next clock plays step 1 (as JX-SEQ and JX-EUC), so all stay in step */
	bool armed = true;
	void clock(int length) {
		length = std::min(std::max(length, 2), 4);
		if (armed) {
			armed = false;
			step = 0;
			return;
		}
		step = (step + 1) % length;
	}
	void reset() {
		step = 0;
		armed = true;
	}
	/** A step saved with the patch, kept inside 0..3 */
	void restore(int s) {
		step = std::min(std::max(s, 0), 3);
		armed = false;
	}
	int current(int length) const {
		return step % std::min(std::max(length, 2), 4);
	}
};

} // namespace shapers
} // namespace jxmp
