/*
 * PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * REC count-in: when the standalone transport starts with REC on, the metronome counts one bar before the song moves.
 * The engine runs meanwhile (the keyboard sounds) and the modules see a stopped transport. Audio thread, no Rack
 * dependency (tests/test_count_in.cpp).
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace patchcore {

struct CountIn {
	uint64_t left = 0, total = 0;  // frames
	bool wasPlaying = false;

	/** Before a part. `armed` = REC and the count-in are on. Counts only when the transport starts: REC pressed while the
	 * song plays punches in at once; a pause or REC off ends the count. */
	void begin(bool playing, bool armed, double framesPerBeat, int beats) {
		if (playing && !wasPlaying && armed)
			left = total = (uint64_t) std::llround(framesPerBeat * std::max(1, beats));
		if (!playing || !armed)
			left = 0;
		wasPlaying = playing;
	}

	bool counting() const {
		return left > 0;
	}

	/** The part ends with the count, so the song starts on the exact frame */
	uint32_t limit(uint32_t frames) const {
		return counting() ? (uint32_t) std::min<uint64_t>(frames, left) : frames;
	}

	/** 4, 3, 2, 1 for the display */
	int beatsLeft(double framesPerBeat) const {
		return (int) std::ceil(left / framesPerBeat - 1e-6);
	}

	/** A beat starts on frame `j` of this part (`accent` = the first one) */
	bool click(uint32_t j, double framesPerBeat, bool* accent) const {
		if (j >= left)
			return false;
		const uint64_t f = total - left + j;
		const uint64_t beat = (uint64_t) (f / framesPerBeat);
		*accent = beat == 0;
		return f == 0 || beat != (uint64_t) ((f - 1) / framesPerBeat);
	}

	/** A key hit on frame `j` belongs to the first beat of the song (the last quarter of a beat before it) */
	bool early(uint32_t j, double framesPerBeat) const {
		return counting() && (double) left - j <= framesPerBeat * 0.25;
	}

	/** After a part */
	void end(uint32_t frames) {
		left -= std::min<uint64_t>(left, frames);
	}
};

} // namespace patchcore
