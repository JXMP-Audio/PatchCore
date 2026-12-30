/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-MACRO: from the big knob to the knobs it moves. No Rack dependency.
 */

#pragma once

#include <cmath>

namespace jxmp {
namespace macro {

inline float unit(float v) {
	return v >= 0.f ? (v <= 1.f ? v : 1.f) : 0.f;  // NaN: 0
}

/** Knob plus CV, 10 % per volt */
inline float position(float knob, float volts) {
	return unit(knob + (std::isfinite(volts) ? volts * 0.1f : 0.f));
}

/** What a macro at `at` sets a knob of the range min..max to; lo..hi is the part of it that is used (lo > hi: down) */
inline float target(float at, float lo, float hi, float min, float max) {
	lo = unit(lo);
	hi = unit(hi);
	return min + (max - min) * unit(lo + (hi - lo) * unit(at));
}

/** Tells when the macro moved. The first place it sees is not a move: opening a patch changes no knob. */
struct Mover {
	bool moved(float at) {
		const bool yes = known && (std::fabs(at - last) > 1e-6f || forced);
		if (yes || !known)
			last = at;
		known = true;
		forced = false;
		return yes;
	}
	/** Write once more, the range has changed */
	void again() { forced = true; }
	void reset() { known = forced = false; }

private:
	float last = 0.f;
	bool known = false, forced = false;
};

} // namespace macro
} // namespace jxmp
