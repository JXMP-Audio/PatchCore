/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-CMP, no Rack dependency: a stereo compressor with a 6 dB soft knee and one gain for both sides. The sound runs
 * 1.5 ms late, so the gain is already down when a hit arrives; without that the first peak slips through and the rest
 * only gets quieter. 0 dB = a peak of 5 V.
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace jxmp {

struct Compressor {
	struct Settings {
		float threshold = -18.f;  // dB
		float ratio = 4.f;
		float attack = 0.005f, release = 0.15f;  // s
		float makeup = 0.f;  // dB
		float mix = 1.f;
		float lowCut = 20.f;  // Hz, only for the key; 20 = off
		bool listen = false;
	};

	/** What it takes away now, dB (the meter) */
	float reduction = 0.f;

	void setSampleRate(float sampleRate) {
		if (sampleRate == fs)
			return;
		fs = sampleRate;
		late = std::max(1, (int) std::lround(fs * 0.0015f));
		for (std::vector<float>* const v : {&delayL, &delayR, &delayKey})
			v->assign(late, 0.f);
		at = 0;
		reduction = level1 = level2 = level3 = peak = 0.f;
		makeup = mix = -1.f;
		glideStep = 1.f - std::exp(-1.f / (fs * 0.005f));
		roundStep = 1.f - std::exp(-1.f / (fs * 0.0002f));
		waitPeak = 0;
		for (HighPass& h : cut)
			h = HighPass();
		last = Settings();
		last.attack = -1.f;
	}

	/** l, r = the sound; keyL, keyR = what is measured (the sound itself, or the sidechain) */
	void process(float l, float r, float keyL, float keyR, const Settings& s, float* outL, float* outR) {
		l = clean(l);
		r = clean(r);
		if (s.attack != last.attack || s.release != last.release || s.lowCut != last.lowCut) {
			attackStep = 1.f - std::exp(-1.f / (fs * std::max(s.attack, 1e-5f)));
			releaseStep = 1.f - std::exp(-1.f / (fs * std::max(s.release, 1e-3f)));
			cutStep = 1.f / (1.f + 2.f * float(M_PI) * s.lowCut / fs);
			last = s;
		}
		keyL = clean(keyL);
		keyR = clean(keyR);
		if (s.lowCut > 20.5f) {
			keyL = cut[1].process(cut[0].process(keyL, cutStep), cutStep);
			keyR = cut[3].process(cut[2].process(keyR, cutStep), cutStep);
		}
		// The peak is held 12 ms (half a wave of 40 Hz), so the gain does not wobble with a deep note
		const float level = std::max(std::fabs(keyL), std::fabs(keyR));
		if (level >= peak) {
			peak = level;
			waitPeak = (int) (fs * 0.012f);
		}
		else if (waitPeak > 0)
			--waitPeak;
		else
			peak += (level - peak) * std::min(1.f, 200.f / fs);

		const float over = 20.f * std::log10(std::max(peak * 0.2f, 1e-6f)) - s.threshold;
		const float slope = 1.f - 1.f / std::max(s.ratio, 1.f);
		const float want = over <= -3.f ? 0.f : over >= 3.f ? slope * over : slope * (over + 3.f) * (over + 3.f) / 12.f;
		level1 += (want - level1) * (want > level1 ? attackStep : releaseStep);
		// Rounded three times (0.2 ms each, inside the 1.5 ms): the start of the fall has no corner that would click
		level2 += (level1 - level2) * roundStep;
		level3 += (level2 - level3) * roundStep;
		reduction += (level3 - reduction) * roundStep;

		const float dryL = delayL[at], dryR = delayR[at], key = delayKey[at];
		delayL[at] = l;
		delayR[at] = r;
		delayKey[at] = 0.5f * (keyL + keyR);
		at = at + 1 < late ? at + 1 : 0;
		if (s.listen) {
			*outL = *outR = std::min(std::max(key, -12.f), 12.f);
			return;
		}
		// The knobs glide in 5 ms
		makeup = makeup < 0.f ? s.makeup : makeup + (s.makeup - makeup) * glideStep;
		mix = mix < 0.f ? s.mix : mix + (s.mix - mix) * glideStep;
		const float gain = 1.f + mix * (std::exp((makeup - reduction) * 0.11512925f) - 1.f);
		*outL = std::min(std::max(dryL * gain, -12.f), 12.f);
		*outR = std::min(std::max(dryR * gain, -12.f), 12.f);
	}

private:
	struct HighPass {
		float before = 0.f, out = 0.f;
		float process(float x, float a) {
			out = a * (out + x - before);
			before = x;
			return out;
		}
	};
	static float clean(float v) {
		return std::isfinite(v) ? std::min(std::max(v, -200.f), 200.f) : 0.f;
	}

	float fs = 0.f, attackStep = 1.f, releaseStep = 1.f, cutStep = 1.f, roundStep = 1.f, glideStep = 1.f, makeup = -1.f, mix = -1.f, peak = 0.f, level1 = 0.f, level2 = 0.f, level3 = 0.f;
	int late = 1, at = 0, waitPeak = 0;
	std::vector<float> delayL, delayR, delayKey;
	HighPass cut[4];
	Settings last;
};

} // namespace jxmp
