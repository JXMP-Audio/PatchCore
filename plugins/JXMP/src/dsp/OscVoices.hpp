/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * All the voices of JX-OSC. Without unison four notes share one SIMD oscillator, with unison a note has its own; only the
 * waves that are used are worked out.
 */

#pragma once

#include "OscillatorCore.hpp"

namespace jxmp {

struct OscVoices {
	using float_4 = simd::float_4;
	typedef VoltageControlledOscillator<16, 16, float_4> Oscillator;
	enum Out { SIN, TRI, SAW, SQR, SUB, MIX, NUM_OUT };

	struct Settings {
		int channels = 1;
		int voices = 1;
		float detune = 0.f;       // cents
		float freq = 0.f;         // octaves from C4
		float fm = 0.f;
		float morph = 0.f, morphCv = 0.f;
		float subLevel = 0.f;
		int subOct = 1;
		bool linear = false, soft = false, fmConnected = false, syncConnected = false;
		/** The outputs with a cable, a bit each (1 << SIN …) */
		int used = (1 << NUM_OUT) - 1;
	};
	/** The input voltages per channel; pw is the final pulse width. Sizes are whole SIMD groups. */
	alignas(16) float pitch[16] = {}, fmIn[16] = {}, sync[16] = {}, pw[16] = {}, morphIn[16] = {};
	alignas(16) float out[NUM_OUT][16] = {};

	/** The waves (bits as in Oscillator::waves) needed for `used` */
	static int wavesFor(const Settings& s) {
		int w = s.used & 15;
		if (s.used & (1 << MIX)) {
			if (s.morphCv != 0.f)
				return 15;
			const float m = std::min(std::max(s.morph, 0.f), 3.f);
			const int i = std::min((int) m, 2);
			w |= m <= (float) i ? 1 << i : m >= (float) (i + 1) ? 1 << (i + 1) : 3 << i;
		}
		return w;
	}

	void process(const Settings& s, float dt) {
		const int channels = std::min(std::max(s.channels, 1), 16);
		// A NaN / Inf on a cable silences its own note, not the ones that share the oscillator
		bool bad[16] = {};
		for (int c = 0; c < channels; ++c) {
			bad[c] = !std::isfinite(pitch[c]) || !std::isfinite(fmIn[c]) || !std::isfinite(sync[c]) || !std::isfinite(pw[c]) || !std::isfinite(morphIn[c]);
			if (bad[c])
				pitch[c] = fmIn[c] = sync[c] = morphIn[c] = 0.f, pw[c] = 0.5f;
			if (s.linear)
				fmIn[c] = coupling[c].process(fmIn[c], dt);
		}
		const int waves = wavesFor(s);
		const bool wantMix = s.used & (1 << MIX);
		const bool wantSub = (s.used & (1 << SUB)) || (wantMix && s.subLevel != 0.f);
		if ((s.voices > 1) != unison) {
			// VOICES went from 1 up or back: the note goes on where it was
			unison = s.voices > 1;
			for (int c = 0; c < 16; ++c) {
				if (unison)
					own[c][0].phase[0] = shared[c / 4].phase[c % 4];
				else
					shared[c / 4].phase[c % 4] = own[c][0].phase[0];
			}
		}
		if (unison)
			processUnison(s, channels, waves, wantSub, dt);
		else
			processShared(s, channels, waves, wantSub, dt);

		for (int c = 0; c < channels; ++c) {
			if (wantMix) {
				const float m = s.morph + (s.morphCv != 0.f ? morphIn[c] / 10.f * 3.f * s.morphCv : 0.f);
				out[MIX][c] = jxmp::morph(out[SIN][c], out[TRI][c], out[SAW][c], out[SQR][c], m) + (wantSub ? s.subLevel * out[SUB][c] : 0.f);
			}
			for (int i = 0; i < NUM_OUT; ++i)
				out[i][c] = bad[c] ? 0.f : std::min(std::max(out[i][c], -12.f), 12.f);
			lastFm[c] = fmIn[c];
			lastSync[c] = sync[c];
		}
	}

private:
	/** VOICES 1: four channels each */
	Oscillator shared[4];
	HalfBand<float_4> sharedHalf[4][4];  // group, wave
	/** VOICES 2-7: up to 7 per channel, four in each */
	Oscillator own[16][2];
	/** With a cable in FM the oscillators run at twice the sample rate: the sidebands above the range of hearing are
	 * filtered out instead of folding back as wrong tones. Lanes: SIN, TRI, SAW, SQR. */
	HalfBand<float_4> ownHalf[16];
	SubDivider sub[16];
	FmCoupling coupling[16];
	alignas(16) float lastFm[16] = {}, lastSync[16] = {};
	bool unison = false;

	/** One sample (one or two steps) of an oscillator; `each(step)` collects its waves */
	template <typename Each>
	static void run(Oscillator& o, const Settings& s, float_4 basePitch, float_4 fm, float_4 fmBefore, float_4 sy, float_4 syBefore, float dt, Each each) {
		const int steps = s.fmConnected ? 2 : 1;
		const float nyquist = 0.5f / dt;
		o.analog = true;
		o.soft = s.soft;
		o.syncEnabled = s.syncConnected;
		for (int k = 0; k < steps; ++k) {
			// The first of two steps is half way between the last and this sample of the cables
			const bool half = steps == 2 && k == 0;
			const float_4 m = (half ? 0.5f * (fmBefore + fm) : fm) * s.fm;
			float_4 p = basePitch;
			if (!s.linear)
				p += m;
			float_4 freq = dsp::FREQ_C4 * dsp::approxExp2_taylor5(p + 30.f) / std::pow(2.f, 30.f);
			if (s.linear)
				// Through-zero, deviation proportional to the carrier (see linearFm)
				freq = linearFm(freq, m);
			o.freq = simd::clamp(freq, -nyquist, nyquist);
			o.process(dt / steps, half ? 0.5f * (syBefore + sy) : sy);
			each(k);
		}
	}

	static bool finite(float_4 v) {  // by value: operator[] is not const
		return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]) && std::isfinite(v[3]);
	}

	void processShared(const Settings& s, int channels, int waves, bool wantSub, float dt) {
		for (int c = 0; c < channels; c += 4) {
			const int g = c / 4;
			Oscillator& o = shared[g];
			o.channels = std::min(channels - c, 4);
			const int fresh = waves & ~o.waves;
			o.setWaves(waves);
			o.setPulseWidth(float_4::load(pw + c));
			float_4 step[2][4];
			run(o, s, s.freq + float_4::load(pitch + c), float_4::load(fmIn + c), float_4::load(lastFm + c), float_4::load(sync + c),
			    float_4::load(lastSync + c), dt, [&](int k) {
				    step[k][0] = o.sin(), step[k][1] = o.tri(), step[k][2] = o.saw(), step[k][3] = o.sqr();
			    });
			bool ok = finite(o.phase);
			for (int w = 0; w < 4; ++w) {
				if (!(waves & (1 << w))) {
					float_4(0.f).store(out[w] + c);
					continue;
				}
				if (fresh & (1 << w))
					sharedHalf[g][w] = HalfBand<float_4>();
				float_4 v = 5.f * (s.fmConnected ? sharedHalf[g][w].process(step[0][w], step[1][w]) : step[0][w]);
				ok = ok && finite(v);
				v.store(out[w] + c);
			}
			for (int l = 0; l < o.channels; ++l)
				out[SUB][c + l] = wantSub ? 5.f * sub[c + l].process(o.phase[l], s.subOct) : 0.f;
			if (!ok) {
				// Never let a bad state stick: restart these oscillators
				o = Oscillator();
				for (int l = 0; l < 4; ++l) {
					sharedHalf[g][l] = HalfBand<float_4>();
					coupling[c + l] = FmCoupling();
					for (int i = 0; i < NUM_OUT; ++i)
						out[i][c + l] = 0.f;
				}
			}
		}
	}

	void processUnison(const Settings& s, int channels, int waves, bool wantSub, float dt) {
		float offsets[8];
		const int voices = unisonOffsets(s.voices, s.detune, offsets);
		const float norm = 1.f / std::sqrt((float) voices);
		// The sub follows the least detuned voice (the middle one for an odd count), so it stays in tune
		int centre = 0;
		for (int k = 1; k < voices; ++k)
			if (std::fabs(offsets[k]) < std::fabs(offsets[centre]))
				centre = k;
		for (int c = 0; c < channels; ++c) {
			float_4 step[2] = {float_4(0.f), float_4(0.f)};
			for (int g = 0; g * 4 < voices; ++g) {
				Oscillator& o = own[c][g];
				const int lanes = std::min(4, voices - g * 4);
				o.channels = lanes;
				o.setWaves(waves);
				o.setPulseWidth(float_4(pw[c]));
				float_4 detune;
				for (int l = 0; l < 4; ++l)
					detune[l] = l < lanes ? offsets[g * 4 + l] / 1200.f : 0.f;
				run(o, s, s.freq + pitch[c] + detune, float_4(fmIn[c]), float_4(lastFm[c]), float_4(sync[c]), float_4(lastSync[c]), dt, [&](int k) {
					float_4 v[4] = {o.sin(), o.tri(), o.saw(), o.sqr()};
					for (int l = 0; l < lanes; ++l)
						step[k] += float_4(v[0][l], v[1][l], v[2][l], v[3][l]);
				});
			}
			float_4 sum = 5.f * norm * (s.fmConnected ? ownHalf[c].process(step[0], step[1]) : step[0]);
			for (int w = 0; w < 4; ++w)
				out[w][c] = waves & (1 << w) ? sum[w] : 0.f;
			out[SUB][c] = wantSub ? 5.f * sub[c].process(own[c][centre / 4].phase[centre % 4], s.subOct) : 0.f;
			if (!finite(sum)) {
				own[c][0] = own[c][1] = Oscillator();
				ownHalf[c] = HalfBand<float_4>();
				coupling[c] = FmCoupling();
				for (int i = 0; i < NUM_OUT; ++i)
					out[i][c] = 0.f;
			}
		}
	}
};

} // namespace jxmp
