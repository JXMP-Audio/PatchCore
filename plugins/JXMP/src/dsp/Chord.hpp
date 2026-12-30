/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-CHORD: one note becomes a chord of the chosen key: which notes, how they lie, what the chord is called, and the
 * gates that strum it. No Rack dependency.
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace jxmp {
namespace chord {

/** ALL_MAJOR and ALL_MINOR know no key: every note gets the same kind of chord */
enum Key { MAJOR, MINOR, DORIAN, PHRYGIAN, LYDIAN, MIXOLYDIAN, HARMONIC_MINOR, ALL_MAJOR, ALL_MINOR, NUM_KEYS };
static const char* const kKeyNames[NUM_KEYS] = {"Major", "Minor", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Harmonic minor", "All major", "All minor"};

enum Type { TRIAD, SEVENTH, NINTH, ADD9, SIXTH, SUS2, SUS4, POWER, NUM_TYPES };
static const char* const kTypeNames[NUM_TYPES] = {"Triad", "Seventh", "Ninth", "Add 9", "Sixth", "Sus 2", "Sus 4", "Power"};

/** INVERSION beyond the three: whichever moves the least from the chord before */
constexpr int SMOOTH = 4;
constexpr int kMost = 5;

static const char* const kNoteNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

struct Settings {
	int key = MAJOR, root = 0, type = TRIAD, inversion = 0, spread = 0;
};

struct Notes {
	int semi[kMost] = {};  // from the lowest up; 0 = C4 = 0 V
	int count = 0;
	int base = 0;    // the note the chord stands on
	int degree = 0;  // of the key, 1 .. 7; 0 without one
	std::string name;
};

inline int wrap(int v, int by) { return ((v % by) + by) % by; }

class Voicer {
public:
	Notes build(const Settings& raw, float volts) {
		Settings s = raw;
		s.key = std::min(std::max(s.key, 0), NUM_KEYS - 1);
		s.root = wrap(s.root, 12);
		s.type = std::min(std::max(s.type, 0), NUM_TYPES - 1);
		s.inversion = std::min(std::max(s.inversion, 0), (int) SMOOTH);
		s.spread = std::min(std::max(s.spread, 0), 2);
		const float semis = std::isfinite(volts) ? std::min(std::max(volts, -5.f), 5.f) * 12.f : 0.f;

		Notes n;
		int scale[7], step = 0;
		scaleOf(s.key, scale);
		if (s.key >= ALL_MAJOR)
			n.base = (int) std::lround(semis);
		else {
			// The nearest note of the key, the lower one of two
			float nearest = 1e9f;
			const int middle = (int) std::floor(semis);
			for (int k = middle - 3; k <= middle + 4; ++k)
				for (int d = 0; d < 7; ++d)
					if (wrap(k - s.root, 12) == scale[d] && std::fabs(semis - k) < nearest - 1e-5f) {
						nearest = std::fabs(semis - k);
						n.base = k;
						step = d;
					}
			n.degree = step + 1;
		}
		auto above = [&](int steps) { return scale[(step + steps) % 7] + 12 * ((step + steps) / 7) - scale[step]; };

		static const int steps[NUM_TYPES][kMost] = {{0, 2, 4, -1, -1}, {0, 2, 4, 6, -1}, {0, 2, 4, 6, 8}, {0, 2, 4, 8, -1}, {0, 2, 4, 5, -1}, {0, 1, 4, -1, -1}, {0, 3, 4, -1, -1}, {0, 4, 7, -1, -1}};
		int has[kMost], count = 0;
		for (int i = 0; i < kMost && steps[s.type][i] >= 0; ++i) {
			int a = above(steps[s.type][i]);
			// What the key has here would grind: the other SUS, or no ninth
			if (s.type == SUS2 && i == 1 && a == 1)
				a = above(3);
			if (s.type == SUS4 && i == 1 && a == 6)
				a = above(1);
			if (steps[s.type][i] == 8 && a == 13)
				continue;
			has[count++] = a;
		}
		n.count = count;
		for (int i = 0; i < count; ++i)
			n.semi[i] = n.base + has[i];
		n.name = std::string(kNoteNames[wrap(n.base, 12)]) + kind(s.type, has, count);

		if (s.inversion == SMOOTH)
			n = nearest(n);
		else
			for (int i = 0; i < std::min(s.inversion, count - 1); ++i)
				raise(n, 0);
		last = n;
		if (s.spread) {
			const Notes close = n;
			// OPEN: the second note goes up; WIDE: every second one (of three: both upper ones)
			for (int i = 1; i < count; i += count == 3 ? 1 : 2) {
				for (int k = 0; k < count; ++k)
					if (n.semi[k] == close.semi[i]) {
						raise(n, k);
						break;
					}
				if (s.spread == 1)
					break;
			}
		}
		if (wrap(n.semi[0] - n.base, 12))
			n.name += std::string("/") + kNoteNames[wrap(n.semi[0], 12)];
		return n;
	}

private:
	Notes last;

	static void scaleOf(int key, int* to) {
		static const int scales[NUM_KEYS][7] = {{0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 6, 7, 9, 11},
		                                        {0, 2, 4, 5, 7, 9, 10}, {0, 2, 3, 5, 7, 8, 11}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 9, 10}};
		std::copy(scales[key], scales[key] + 7, to);
	}

	/** One note an octave up (further if it is taken), the rest in order again */
	static void raise(Notes& n, int i) {
		int v = n.semi[i];
		do
			v += 12;
		while (std::find(n.semi, n.semi + n.count, v) != n.semi + n.count);
		n.semi[i] = v;
		std::sort(n.semi, n.semi + n.count);
	}
	static void lower(Notes& n) {
		int v = n.semi[n.count - 1];
		do
			v -= 12;
		while (std::find(n.semi, n.semi + n.count, v) != n.semi + n.count);
		n.semi[n.count - 1] = v;
		std::sort(n.semi, n.semi + n.count);
	}

	/** The voicing with the shortest ways from the chord before, never further than half an octave from the played note */
	Notes nearest(const Notes& n) const {
		if (!last.count)
			return n;
		auto ways = [&](const Notes& c) {
			int sum = 0;
			for (int side = 0; side < 2; ++side) {
				const Notes &a = side ? last : c, &b = side ? c : last;
				for (int i = 0; i < a.count; ++i) {
					int least = 1000;
					for (int k = 0; k < b.count; ++k)
						least = std::min(least, std::abs(a.semi[i] - b.semi[k]));
					sum += least;
				}
			}
			return sum;
		};
		Notes best = n, up = n, down = n;
		int least = ways(n);
		for (int i = 0; i < n.count / 2; ++i) {
			raise(up, 0);
			lower(down);
			for (const Notes* c : {&down, &up})
				if (ways(*c) < least) {
					least = ways(*c);
					best = *c;
				}
		}
		return best;
	}

	static std::string kind(int type, const int* has, int count) {
		auto with = [&](int semis) { return std::find(has, has + count, semis) != has + count; };
		if (type == POWER)
			return with(7) ? "5" : "b5";
		if (type == SUS2 || type == SUS4)
			return std::string(with(5) ? "sus4" : "sus2") + (with(6) && !with(7) ? "b5" : "");
		const bool minor = with(3), dim = minor && with(6), aug = with(8) && !with(7);
		if (type == SEVENTH || type == NINTH) {
			const std::string number = with(14) || with(15) ? "9" : "7";
			if (dim)
				return with(9) ? "dim7" : "m" + number + "b5";
			if (aug)
				return (with(11) ? "maj" : "") + number + "#5";
			if (minor)
				return with(11) ? "m(maj" + number + ")" : "m" + number;
			return with(11) ? "maj" + number : number;
		}
		const std::string triad = dim ? "dim" : minor ? "m" : aug ? "aug" : "";
		if (type == ADD9)
			return with(14) || with(15) ? triad + "add9" : triad;
		if (type == SIXTH)
			return triad + (with(9) ? "6" : "b6");
		return triad;
	}
};

/** Sends the chord out: every note its own gate, one after the other when strummed */
class Player {
public:
	float volts[kMost] = {};
	int channels = 1;

	void setRate(float rate) { dt = 1.f / rate; }
	bool gate(int i) const { return on && gateIn[i] <= 0.f && i < channels; }

	/** `key`: is it down; without a gate cable (`gated` = false) it always is and every new chord starts anew.
	 * `strum`: seconds from note to note, below zero from the top down */
	void process(const Notes& n, bool key, bool gated, float strum) {
		const bool changed = n.count != channels || !same(n);
		if (gated ? key && !on : changed || !on) {
			channels = std::max(1, n.count);
			for (int i = 0; i < channels; ++i) {
				pitchIn[i] = std::fabs(strum) * (strum < 0.f ? channels - 1 - i : i);
				gateIn[i] = pitchIn[i] + (gated || !on ? 0.f : 0.001f);
			}
			on = true;
		}
		else if (gated && !key)
			on = false;
		std::copy(n.semi, n.semi + kMost, seen);
		if (!on)
			return;  // the pitch stays for the release
		channels = std::max(1, n.count);
		for (int i = 0; i < channels; ++i) {
			if (pitchIn[i] <= 0.f)
				volts[i] = n.semi[i] / 12.f;
			else
				pitchIn[i] -= dt;
			if (gateIn[i] > 0.f)
				gateIn[i] -= dt;
		}
	}

private:
	float dt = 1.f / 48000.f, pitchIn[kMost] = {}, gateIn[kMost] = {};
	int seen[kMost] = {};
	bool on = false;

	bool same(const Notes& n) const { return std::equal(n.semi, n.semi + n.count, seen); }
};

} // namespace chord
} // namespace jxmp
