/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Based on VCV Fundamental (GPL-3.0-or-later), src/VCO.cpp, Copyright (C) VCV and contributors.
 * Band-limited oscillator core. Changes: namespace; the analogue saw centred on 0 V (no DC); through-zero frequency
 * (a negative freq runs the phase backwards, for linear FM per the FM equation); a pure sine (FM needs one); SOFT sync is a
 * restart without the click (it reversed the direction).
 */

#pragma once

#include <algorithm>

#include "../plugin.hpp"
#include "Osc.hpp"

namespace jxmp {

// Accurate only on [0, 1]
template <typename T>
T sin2pi_pade_05_7_6(T x) {
	x -= 0.5f;
	return (T(-6.28319) * x + T(35.353) * simd::pow(x, 3) - T(44.9043) * simd::pow(x, 5) + T(16.0951) * simd::pow(x, 7))
	       / (1 + T(0.953136) * simd::pow(x, 2) + T(0.430238) * simd::pow(x, 4) + T(0.0981408) * simd::pow(x, 6));
}

template <typename T>
T sin2pi_pade_05_5_4(T x) {
	x -= 0.5f;
	return (T(-6.283185307) * x + T(33.19863968) * simd::pow(x, 3) - T(32.44191367) * simd::pow(x, 5))
	       / (1 + T(1.296008659) * simd::pow(x, 2) + T(0.7028072946) * simd::pow(x, 4));
}

template <typename T>
T expCurve(T x) {
	return (3 + x * (-13 + 5 * x)) / (3 + 2 * x);
}


template <int OVERSAMPLE, int QUALITY, typename T>
struct VoltageControlledOscillator {
	bool analog = false;
	bool soft = false;
	bool syncEnabled = false;
	/** The waves somebody listens to, a bit each: 1 sin, 2 tri, 4 saw, 8 sqr. The others are not worked out. */
	int waves = 15;
	// For optimizing in serial code
	int channels = 0;

	T lastSyncValue = 0.f;
	T phase = 0.f;
	T freq = 0.f;
	T pulseWidth = 0.5f;
	SyncFade syncFade[4];  // SOFT sync, one per lane

	dsp::TRCFilter<T> sqrFilter;

	dsp::MinBlepGenerator<QUALITY, OVERSAMPLE, T> sqrMinBlep;
	dsp::MinBlepGenerator<QUALITY, OVERSAMPLE, T> sawMinBlep;
	dsp::MinBlepGenerator<QUALITY, OVERSAMPLE, T> triMinBlep;
	dsp::MinBlepGenerator<QUALITY, OVERSAMPLE, T> sinMinBlep;

	T sqrValue = 0.f;
	T sawValue = 0.f;
	T triValue = 0.f;
	T sinValue = 0.f;

	/** Chooses the waves; one that starts again starts without the rest of an old edge */
	void setWaves(int w) {
		const int fresh = w & ~waves;
		waves = w;
		if (!fresh)
			return;
		dsp::MinBlepGenerator<QUALITY, OVERSAMPLE, T>* const blep[4] = {&sinMinBlep, &triMinBlep, &sawMinBlep, &sqrMinBlep};
		for (int k = 0; k < 4; ++k)
			if (fresh & (1 << k))
				std::fill(blep[k]->buf, blep[k]->buf + 2 * QUALITY, T(0.f));
	}

	void setPulseWidth(T pulseWidth) {
		const float pwMin = 0.01f;
		this->pulseWidth = simd::clamp(pulseWidth, pwMin, 1.f - pwMin);
	}

	void process(float deltaTime, T syncValue) {
		// Advance phase; a negative freq (through-zero linear FM) runs it backwards
		T deltaPhase = simd::clamp(freq * deltaTime, -0.35f, 0.35f);
		phase += deltaPhase;
		// Wrap phase
		phase -= simd::floor(phase);
		// Running backwards, keep the phase in (0, 1]: landing exactly on 0 would hide the next wrap from the
		// crossing test below (no minBLEP, a click)
		const T backwards = deltaPhase < 0.f;
		phase = simd::ifelse(backwards & (phase == 0.f), 1.f, phase);
		// The direction of travel
		const T dir = simd::ifelse(backwards, -1.f, 1.f);

		if (waves & 8) {
			// Jump sqr when crossing 0, or 1 if backwards
			T wrapPhase = backwards & 1.f;
			T wrapCrossing = (wrapPhase - (phase - deltaPhase)) / deltaPhase;
			int wrapMask = simd::movemask((0 < wrapCrossing) & (wrapCrossing <= 1.f));
			if (wrapMask) {
				for (int i = 0; i < channels; i++) {
					if (wrapMask & (1 << i)) {
						T mask = simd::movemaskInverse<T>(1 << i);
						float p = wrapCrossing[i] - 1.f;
						T x = mask & (2.f * dir);
						sqrMinBlep.insertDiscontinuity(p, x);
					}
				}
			}

			// Jump sqr when crossing `pulseWidth`
			T pulseCrossing = (pulseWidth - (phase - deltaPhase)) / deltaPhase;
			int pulseMask = simd::movemask((0 < pulseCrossing) & (pulseCrossing <= 1.f));
			if (pulseMask) {
				for (int i = 0; i < channels; i++) {
					if (pulseMask & (1 << i)) {
						T mask = simd::movemaskInverse<T>(1 << i);
						float p = pulseCrossing[i] - 1.f;
						T x = mask & (-2.f * dir);
						sqrMinBlep.insertDiscontinuity(p, x);
					}
				}
			}
		}

		if (waves & 4) {
			// Jump saw when crossing 0.5
			T halfCrossing = (0.5f - (phase - deltaPhase)) / deltaPhase;
			int halfMask = simd::movemask((0 < halfCrossing) & (halfCrossing <= 1.f));
			if (halfMask) {
				for (int i = 0; i < channels; i++) {
					if (halfMask & (1 << i)) {
						T mask = simd::movemaskInverse<T>(1 << i);
						float p = halfCrossing[i] - 1.f;
						T x = mask & (-2.f * dir);
						sawMinBlep.insertDiscontinuity(p, x);
					}
				}
			}
		}

		for (int i = 0; i < channels; i++)
			if (syncFade[i].active())
				syncFade[i].step(deltaTime / SyncFade::kSeconds);

		// Detect sync
		// Might be NAN or outside of [0, 1) range
		if (syncEnabled) {
			T deltaSync = syncValue - lastSyncValue;
			T syncCrossing = -lastSyncValue / deltaSync;
			lastSyncValue = syncValue;
			T sync = (0.f < syncCrossing) & (syncCrossing <= 1.f) & (syncValue >= 0.f);
			int syncMask = simd::movemask(sync);
			if (syncMask) {
				T newPhase = simd::ifelse(sync, (1.f - syncCrossing) * deltaPhase, phase);
				// Restarting while running backwards lands just below 1, not below 0
				newPhase -= simd::floor(newPhase);
				if (soft) {
					// The same restart, its jump faded out (see SyncFade)
					const T before[4] = {sin(phase), tri(phase), saw(phase), sqr(phase)};
					const T after[4] = {sin(newPhase), tri(newPhase), saw(newPhase), sqr(newPhase)};
					for (int i = 0; i < channels; i++) {
						if (syncMask & (1 << i)) {
							const float b[4] = {before[0][i], before[1][i], before[2][i], before[3][i]};
							const float a[4] = {after[0][i], after[1][i], after[2][i], after[3][i]};
							syncFade[i].start(b, a);
						}
					}
				}
				else {
					// Insert minBLEP for sync
					for (int i = 0; i < channels; i++) {
						if (syncMask & (1 << i)) {
							T mask = simd::movemaskInverse<T>(1 << i);
							float p = syncCrossing[i] - 1.f;
							T x;
							x = mask & (sqr(newPhase) - sqr(phase));
							sqrMinBlep.insertDiscontinuity(p, x);
							x = mask & (saw(newPhase) - saw(phase));
							sawMinBlep.insertDiscontinuity(p, x);
							x = mask & (tri(newPhase) - tri(phase));
							triMinBlep.insertDiscontinuity(p, x);
							x = mask & (sin(newPhase) - sin(phase));
							sinMinBlep.insertDiscontinuity(p, x);
						}
					}
				}
				phase = newPhase;
			}
		}

		T fade[4] = {T(0.f), T(0.f), T(0.f), T(0.f)};
		for (int i = 0; i < channels; i++)
			if (syncFade[i].active())
				for (int w = 0; w < 4; w++)
					fade[w][i] = syncFade[i].offset(w);

		if (waves & 8) {
			sqrValue = sqr(phase) + fade[3];
			sqrValue += sqrMinBlep.process();

			if (analog) {
				sqrFilter.setCutoffFreq(20.f * deltaTime);
				sqrFilter.process(sqrValue);
				sqrValue = sqrFilter.highpass() * 0.95f;
			}
		}
		if (waves & 4)
			sawValue = saw(phase) + fade[2] + sawMinBlep.process();
		if (waves & 2)
			triValue = tri(phase) + fade[1] + triMinBlep.process();
		if (waves & 1)
			sinValue = sin(phase) + fade[0] + sinMinBlep.process();
	}

	T sin(T phase) {
		// A pure sine in both modes (harmonics below −120 dB): FM needs one, the parabolic "analog" sine (3rd harmonic
		// −29 dB) added sidebands that are not in the FM equation
		return sin2pi_pade_05_7_6(phase);
	}
	T sin() {
		return sinValue;
	}

	T tri(T phase) {
		T v;
		if (analog) {
			T x = phase + 0.25f;
			x -= simd::trunc(x);
			T halfX = (x >= 0.5f);
			x *= 2;
			x -= simd::trunc(x);
			v = expCurve(x) * simd::ifelse(halfX, 1.f, -1.f);
		}
		else {
			v = 1 - 4 * simd::fmin(simd::fabs(phase - 0.25f), simd::fabs(phase - 1.25f));
		}
		return v;
	}
	T tri() {
		return triValue;
	}

	T saw(T phase) {
		T v;
		T x = phase + 0.5f;
		x -= simd::trunc(x);
		if (analog) {
			v = -expCurve(x) - kAnalogSawMean;  // no DC (see dsp/Osc.hpp)
		}
		else {
			v = 2 * x - 1;
		}
		return v;
	}
	T saw() {
		return sawValue;
	}

	T sqr(T phase) {
		T v = simd::ifelse(phase < pulseWidth, 1.f, -1.f);
		return v;
	}
	T sqr() {
		return sqrValue;
	}

	T light() {
		return simd::sin(2 * T(M_PI) * phase);
	}
};

} // namespace jxmp
