/*
 * PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * What is typed into TEMPO and SIG of the transport bar. No Rack dependency (tests/test_transport_entry.cpp).
 */

#pragma once

#include <string>

namespace patchcore {

/** Reads digits at `i`, at most six; false when there are none or more */
inline bool readNumber(const std::string& s, size_t& i, int* out) {
	const size_t from = i;
	int n = 0;
	for (; i < s.size() && s[i] >= '0' && s[i] <= '9'; ++i) {
		if (i - from >= 6)
			return false;
		n = n * 10 + (s[i] - '0');
	}
	*out = n;
	return i > from;
}

inline void skipSpaces(const std::string& s, size_t& i) {
	while (i < s.size() && (s[i] == ' ' || s[i] == '\t'))
		++i;
}

/** "128", "92.5", "92,5", "140 bpm": held in 20..999. False, and `bpm` stays, when it is no tempo. Independent of
the system's decimal sign. */
inline bool parseTempo(const std::string& s, double* bpm) {
	size_t i = 0;
	int whole = 0, part = 0;
	double value = 0.0;
	skipSpaces(s, i);
	if (!readNumber(s, i, &whole))
		return false;
	value = whole;
	if (i < s.size() && (s[i] == '.' || s[i] == ',')) {
		const size_t from = ++i;
		if (readNumber(s, i, &part)) {
			double scale = 1.0;
			for (size_t k = from; k < i; ++k)
				scale *= 10.0;
			value += part / scale;
		}
	}
	skipSpaces(s, i);
	if (i + 3 == s.size() && (s[i] | 32) == 'b' && (s[i + 1] | 32) == 'p' && (s[i + 2] | 32) == 'm')
		i = s.size();
	if (i != s.size() || value <= 0.0)
		return false;
	*bpm = value < 20.0 ? 20.0 : value > 999.0 ? 999.0 : value;
	return true;
}

/** "3/4", "7 8", or only the beats ("5"): 1..16 beats of a 2nd, 4th, 8th or 16th. False, and both stay, otherwise. */
inline bool parseSignature(const std::string& s, int* beats, int* unit) {
	size_t i = 0;
	int b = 0, u = *unit;
	skipSpaces(s, i);
	if (!readNumber(s, i, &b))
		return false;
	skipSpaces(s, i);
	if (i < s.size()) {
		if (s[i] == '/')
			++i;
		skipSpaces(s, i);
		if (!readNumber(s, i, &u))
			return false;
		skipSpaces(s, i);
		if (u != 2 && u != 4 && u != 8 && u != 16)
			return false;
	}
	if (i != s.size() || b < 1 || b > 16)
		return false;
	*beats = b;
	*unit = u;
	return true;
}

} // namespace patchcore
