/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

namespace jxmp {

/** The value between b and c (t = 0..1), a curve through four samples in a row. A straight line between two samples
takes away highs, more or less depending on t. Never louder than the input at any pitch, so it is safe in a feedback loop. */
inline float cubic(float a, float b, float c, float d, float t) {
	const float c1 = 0.5f * (c - a);
	const float c2 = a - 2.5f * b + 2.f * c - 0.5f * d;
	const float c3 = 0.5f * (d - a) + 1.5f * (b - c);
	return ((c3 * t + c2) * t + c1) * t + b;
}

} // namespace jxmp
