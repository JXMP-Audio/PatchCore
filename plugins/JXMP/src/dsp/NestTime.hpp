/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-NEST transport, no Rack dependency: the DAW gives one position per host block (e.g. 512 frames), the hosted
 * plugin runs in 64-frame blocks. Each of them gets the position moved on by its offset in the host block, so a
 * sequencer in the plugin (JX808 with SYNC = DAW) sees time move every block, not stand still and then jump.
 */

#pragma once
#include <cmath>
#include <cstdint>

namespace jxmp {
namespace nest {

struct HostTime {
	bool playing = false, valid = false;
	uint64_t frame = 0;
	int32_t bar = 1, beat = 1, beatsPerBar = 4;
	double tick = 0.0, barStartTick = 0.0, ticksPerBeat = 1920.0, bpm = 120.0;
};

/** The position `frames` later (or earlier, when negative) at the same tempo. A stopped transport stays put. */
inline HostTime advance(HostTime t, int64_t frames, double sampleRate) {
	if (!t.playing || frames == 0 || sampleRate <= 0.0)
		return t;
	t.frame = frames < 0 && (uint64_t) -frames > t.frame ? 0 : (uint64_t) ((int64_t) t.frame + frames);
	if (!t.valid || t.ticksPerBeat <= 0.0 || t.beatsPerBar < 1 || t.bpm <= 0.0)
		return t;
	const double tpb = t.ticksPerBeat;
	const double ticksPerBar = tpb * t.beatsPerBar;
	double total = ((double) (t.bar - 1) * t.beatsPerBar + (t.beat - 1)) * tpb + t.tick;
	total += (double) frames / sampleRate * t.bpm / 60.0 * tpb;
	if (total < 0.0)
		total = 0.0;
	const int32_t bar = (int32_t) std::floor(total / ticksPerBar) + 1;
	const double inBar = total - (bar - 1) * ticksPerBar;
	int32_t beat = (int32_t) std::floor(inBar / tpb) + 1;
	double tick = inBar - (beat - 1) * tpb;
	if (beat > t.beatsPerBar) {  // rounding at the very end of a bar
		beat = t.beatsPerBar;
		tick = tpb - 1e-9;
	}
	t.barStartTick += (double) (bar - t.bar) * ticksPerBar;
	if (t.barStartTick < 0.0)
		t.barStartTick = 0.0;
	t.bar = bar;
	t.beat = beat;
	t.tick = tick < 0.0 ? 0.0 : tick;
	return t;
}

}  // namespace nest
}  // namespace jxmp
