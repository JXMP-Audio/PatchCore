/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-GRN: a cloud of grains, short pieces that fade in and out as a bell, read from a sample or from the last seconds
 * of the live input. No Rack dependency.
 */

#pragma once

#include "Sampler.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace jxmp {
namespace grains {

struct Settings {
	float position = 0.4f;  // 0..1 through the source; live: 1 = now
	float size = 0.15f;     // seconds
	float density = 20.f;   // grains per second
	float spray = 0.1f;     // 0..1 of the source, around the position
	float pitch = 0.f;      // semitones
	float detune = 0.f;     // each grain up to this many semitones off
	float reverse = 0.f;    // 0..1, the chance to play backwards
	float width = 0.8f;     // 0..1
	bool freeze = false;    // the live sound is not recorded any further
};

struct Cloud {
	static constexpr int kGrains = 64, kBins = 240;
	static constexpr float kLiveSeconds = 4.f;

	/** For the display: where a grain is (0..1 through the source), how long, how loud on each side */
	struct Shown {
		std::atomic<float> at{0.f}, span{0.f}, left{0.f}, right{0.f};
	};
	Shown shown[kGrains];
	std::atomic<int> shownCount{0};
	std::atomic<bool> shownLive{false};
	/** Peaks of the live sound; bin b holds the sound of kBins equal parts, `newest` is the one being written */
	std::atomic<float> liveBins[kBins] = {};
	std::atomic<int> newestBin{0};

	void setSampleRate(float rate) {
		fs = rate > 1000.f ? rate : 48000.f;
		size = (int) (fs * kLiveSeconds) / kBins * kBins;
		ring[0].assign(size, 0.f);
		ring[1].assign(size, 0.f);
		head = 0;
		filled = 0;
		for (auto& b : liveBins)
			b = 0.f;
		stopAll();
	}

	/** Swapped in after a 5 ms fade. The caller keeps the old one alive: nothing is freed on the audio thread. */
	void setSample(std::shared_ptr<const sampler::SampleData> s) { next = std::move(s); }
	const sampler::SampleData* sample() const { return current.get(); }

	/** inL / inR in volts; `patched`: they are the source, else the sample is. `on`: new grains start. */
	void process(float inL, float inR, bool patched, bool on, const Settings& s, float* outL, float* outR) {
		if (patched && !s.freeze)
			record(clean(inL), clean(inR));
		// Another source: fade out, change, go on
		if (patched != live || (!patched && current != next)) {
			fade -= 1.f / (0.005f * fs);
			if (fade <= 0.f) {
				stopAll();
				live = patched;
				if (!patched)
					current = next;
			}
		}
		else
			fade = std::min(1.f, fade + 1.f / (0.005f * fs));

		const double frames = live ? filled : current ? (double) current->frames() : 0.0;
		const float density = clampf(s.density, 0.1f, 200.f), seconds = clampf(s.size, 0.005f, 2.f);
		wait -= 1.0;
		if (on && frames >= 64.0 && fade >= 1.f && wait <= 0.0) {
			wait = fs / density * (0.5f + random());
			start(s, seconds, frames);
		}
		else if (wait < 0.0)
			wait = 0.0;

		float l = 0.f, r = 0.f;
		int count = 0;
		for (Grain& g : grain) {
			if (g.n >= g.length)
				continue;
			// The bell as a turning vector: no sine per sample
			const float w = 0.5f - 0.5f * g.c;
			const float c = g.c * g.stepC - g.s * g.stepS;
			g.s = g.c * g.stepS + g.s * g.stepC;
			g.c = c;
			float a, b;
			read(g, a, b);
			l += a * w * g.left;
			r += b * w * g.right;
			g.at += g.step;
			++g.n;
			++count;
		}
		// Many grains add up like noise (by the root), but live grains of the same moment add up fully
		const float over = std::max(1.f, std::min(density * seconds * 0.5f, kGrains * 0.5f));
		float same = 0.f;
		if (live && !s.freeze)
			same = std::max(0.f, 1.f - std::fabs(s.spray) * size / (0.004f * fs)) * std::max(0.f, 1.f - 20.f * (std::fabs(s.pitch) + std::fabs(s.detune)))
			     * (1.f - clampf(s.reverse, 0.f, 1.f));
		const float want = 1.f / (same * over + (1.f - same) * std::sqrt(over));
		level += (want - level) * (1.f / (0.03f * fs));
		*outL = sampler::softLimit10(l * level * fade);
		*outR = sampler::softLimit10(r * level * fade);

		if (++tick >= 256) {
			tick = 0;
			show(count, frames);
		}
	}

private:
	struct Grain {
		double at = 0.0, step = 1.0;  // frames of the source
		int n = 0, length = 0;
		float left = 1.f, right = 1.f;
		float c = 1.f, s = 0.f, stepC = 1.f, stepS = 0.f;
		int taps = 0;                 // 0 = cubic; more: averaged, so a raised pitch has no false tones
	};
	Grain grain[kGrains];
	std::vector<float> ring[2];
	std::shared_ptr<const sampler::SampleData> current, next;
	float fs = 48000.f, level = 1.f, fade = 1.f, binPeak = 0.f;
	int size = 0, head = 0, filled = 0, tick = 0;
	bool live = false;
	double wait = 0.0;
	uint32_t seed = 0x2545f491u;

	static float clampf(float v, float lo, float hi) { return v >= lo ? (v <= hi ? v : hi) : lo; }  // NaN: lo
	static float clean(float v) { return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f; }
	float random() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return (seed >> 8) / 16777216.f;
	}
	void stopAll() {
		for (Grain& g : grain)
			g.n = g.length = 0;
		wait = 0.0;
	}

	void record(float l, float r) {
		if (size == 0)
			return;
		ring[0][head] = l;
		ring[1][head] = r;
		binPeak = std::max(binPeak, std::max(std::fabs(l), std::fabs(r)));
		const int perBin = size / kBins, bin = head / perBin;
		if (head % perBin == perBin - 1) {
			liveBins[bin].store(binPeak, std::memory_order_relaxed);
			newestBin.store(bin, std::memory_order_relaxed);
			binPeak = 0.f;
		}
		head = head + 1 == size ? 0 : head + 1;
		filled = std::min(filled + 1, size);
	}

	void start(const Settings& s, float seconds, double frames) {
		Grain* g = nullptr;
		for (Grain& x : grain)
			if (x.n >= x.length) {
				g = &x;
				break;
			}
		if (!g)
			return;
		const float semis = clampf(s.pitch + s.detune * (2.f * random() - 1.f), -60.f, 60.f);
		const double speed = std::min(16.0, std::pow(2.0, semis / 12.0) * (live ? 1.0 : current->rate / fs));
		int length = std::max(16, (int) (seconds * fs));
		// Longer than the source has: shorter
		length = std::max(16, std::min(length, (int) ((frames - 8.0) * (live ? 0.45 : 1.0) / speed)));
		const double run = speed * length;
		const bool back = random() < s.reverse;
		// Live: counted back from now, so the place holds still while the first seconds fill up
		const double whole = live ? (double) size : frames;
		double at = (clampf(s.position, 0.f, 1.f) + clampf(s.spray, 0.f, 1.f) * (random() - 0.5f)) * whole + frames - whole;
		// The grain stays inside the sound. Live: also away from the oldest part, which is being recorded over.
		const double first = 4.0 + (live && filled == size ? length : 0);
		if (back)
			at = std::min(std::max(at + run, first + run), frames - 4.0);
		else
			at = std::max(first, std::min(at, frames - 4.0 - run));
		g->at = live ? at + head - filled + size : at;
		g->step = back ? -speed : speed;
		g->n = 0;
		g->length = length;
		const float p = 0.5f + clampf(s.width, 0.f, 1.f) * (random() - 0.5f), quarter = 1.57079633f;
		g->left = std::cos(p * quarter) * 1.41421356f;
		g->right = std::sin(p * quarter) * 1.41421356f;
		const double turn = 6.283185307179586 / length;
		g->stepC = (float) std::cos(turn);
		g->stepS = (float) std::sin(turn);
		g->c = (float) std::cos(turn * 0.5);
		g->s = (float) std::sin(turn * 0.5);
		g->taps = speed > 1.2 ? std::min(64, 2 * (int) std::ceil(speed * 2.0)) : 0;
	}

	/** Volts at frame i of the source, silence outside */
	void frame(long i, float& l, float& r) const {
		if (live) {
			const int k = (int) (i % size);
			l = ring[0][k < 0 ? k + size : k];
			r = ring[1][k < 0 ? k + size : k];
			return;
		}
		l = r = 0.f;
		if (i < 0 || i >= (long) current->frames())
			return;
		l = 5.f * current->l[i];
		r = current->stereo && i < (long) current->r.size() ? 5.f * current->r[i] : l;
	}

	void read(const Grain& g, float& l, float& r) const {
		const long i = (long) std::floor(g.at);
		const float f = (float) (g.at - i);
		float a[4], b[4];
		if (g.taps == 0) {
			for (int k = 0; k < 4; ++k)
				frame(i + k - 1, a[k], b[k]);
			auto cubic = [f](const float* v) {
				return v[1] + 0.5f * f * (v[2] - v[0] + f * (2.f * v[0] - 5.f * v[1] + 4.f * v[2] - v[3] + f * (3.f * (v[1] - v[2]) + v[3] - v[0])));
			};
			l = cubic(a);
			r = cubic(b);
		}
		else {
			// A bell-shaped average over the frames this step passes
			float sum = 0.f;
			l = r = 0.f;
			const float half = g.taps * 0.5f;
			for (int k = 0; k < g.taps; ++k) {
				const float d = (k + 1.f - half - f) / half, q = 1.f - d * d, w = q > 0.f ? q * q : 0.f;
				frame(i + k + 1 - (int) half, a[0], b[0]);
				l += w * a[0];
				r += w * b[0];
				sum += w;
			}
			l /= sum;
			r /= sum;
		}
		l = std::isfinite(l) ? l : 0.f;
		r = std::isfinite(r) ? r : 0.f;
	}

	void show(int count, double frames) {
		shownCount.store(count, std::memory_order_relaxed);
		shownLive.store(live, std::memory_order_relaxed);
		for (int k = 0; k < kGrains; ++k) {
			const Grain& g = grain[k];
			if (g.n >= g.length || frames < 1.0) {
				shown[k].span.store(0.f, std::memory_order_relaxed);
				continue;
			}
			double at = g.at;
			if (live) {
				at = std::fmod(at - head, (double) size);
				at = (at < 0 ? at + size : at) - (size - filled);
			}
			const float w = 0.5f - 0.5f * g.c;
			shown[k].at.store((float) (at / frames), std::memory_order_relaxed);
			shown[k].left.store(w * g.left, std::memory_order_relaxed);
			shown[k].right.store(w * g.right, std::memory_order_relaxed);
			shown[k].span.store((float) (std::fabs(g.step) * g.length / frames), std::memory_order_relaxed);
		}
	}
};

} // namespace grains
} // namespace jxmp
