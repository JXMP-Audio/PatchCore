/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-ARP: plays the notes of a held chord one after the other. Eight orders, up to four octaves, ten rhythms, on its
 * own tempo, on the transport or on clock pulses. No Rack dependency.
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace jxmp {
namespace arp {

enum Mode { UP, DOWN, UP_DOWN, DOWN_UP, IN_OUT, PLAYED, RANDOM, CHORD, NUM_MODES };

/** Lengths of one step in beats */
static const double kRates[] = {4.0, 2.0, 1.0, 2.0 / 3.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125};
constexpr int kNumRates = 9;

/** x plays, anything else is a rest; the pattern goes round */
struct Rhythm {
	const char* name;
	const char* steps;
	int length;
};
static const Rhythm kRhythms[] = {
	{"Straight", "x", 1}, {"Gallop", "x.xx", 4}, {"Turned", "xxx.", 4}, {"Offbeat", "..x.", 4}, {"Tresillo", "x..x..x.", 8},
	{"Cinquillo", "x.xx.xx.", 8}, {"Pulse", "x.x.x.xx", 8}, {"Dotted", "x..x..x..x..x.x.", 16}, {"Clave", "x..x..x...x.x...", 16},
	{"Bossa", "x..x..x...x..x..", 16},
};
constexpr int kNumRhythms = 10;

struct Settings {
	int mode = UP, octaves = 1, rate = 4, rhythm = 0;
	float gate = 0.5f;   // part of a step; 1 = the notes run into one another
	float swing = 0.5f;  // where in a pair of steps the second one starts
	float bpm = 120.f;
	bool hold = false;
};

/** What leads: pulses (clocked), the transport (playing, at `beats`), or neither: its own tempo from the first key on */
struct Time {
	bool clocked = false, pulse = false, playing = false, reset = false;
	double beats = 0.0;
};

/** Which of `total` notes, low to high, comes `k`-th */
inline int orderOf(int mode, int total, long k) {
	if (total <= 1)
		return 0;
	const int bounce = 2 * total - 2;
	switch (mode) {
	case DOWN: return total - 1 - (int) (k % total);
	case UP_DOWN: {
		const int i = (int) (k % bounce);
		return i < total ? i : bounce - i;
	}
	case DOWN_UP: {
		const int i = (int) (k % bounce);
		return total - 1 - (i < total ? i : bounce - i);
	}
	case IN_OUT: {
		const int i = (int) (k % total);
		return i % 2 ? total - 1 - i / 2 : i / 2;
	}
	default: return (int) (k % total);
	}
}

class Arp {
public:
	// What plays now
	float volts[16] = {}, velocity[16] = {};
	int channels = 1;

	void setRate(float rate) { dt = 1.0 / rate; }
	bool gate() const { return open && gap <= 0.0; }
	int count() const { return size; }
	/** The held notes from the lowest up, for the window */
	float sorted(int i) const { return notes[rank[i]].volts; }
	/** For the window: the step that is on, and the number of the note that sounds in it or comes next */
	long step() const { return current; }
	long note() const { return next - (sounded ? 1 : 0); }

	void restart() {
		next = 0;
		position = 0;
		number = kNever;
		own = 0.0;
	}

	/** `gates`: bit c = the key on channel c is down */
	void process(const Settings& raw, const Time& time, const float* v, const float* vel, unsigned gates, int inputs) {
		s = raw;
		const bool wasEmpty = size == 0;
		keys(v, vel, inputs >= 16 ? gates : gates & ((1u << std::max(0, inputs)) - 1));
		if (time.reset)
			restart();
		if (wasEmpty && size) {
			next = 0;
			if (!time.playing || time.clocked)
				position = 0;
			if (!time.clocked && !time.playing)
				restart();
			// Pressed a little after its step: it still gets it
			else if (sinceTick < 0.25 * length)
				fire = kGather;
		}

		sinceTick += dt;
		if (time.clocked) {
			if (time.pulse) {
				if (ticked)
					length = std::min(std::max(sinceTick, 0.002), 8.0);
				ticked = true;
				tick(kSettle);
			}
		}
		else {
			ticked = false;
			const int rate = std::min(std::max(s.rate, 0), kNumRates - 1);
			const double bpm = std::isfinite(s.bpm) ? std::min(std::max((double) s.bpm, 10.0), 999.0) : 120.0;
			const double swing = std::isfinite(s.swing) ? std::min(std::max((double) s.swing, 0.5), 0.75) : 0.5;
			const double beats = time.playing ? time.beats : own, pair = 2.0 * kRates[rate];
			const double whole = std::floor(beats / pair + 1e-9), part = beats / pair - whole;
			const bool second = part >= swing - 1e-9;
			const long now = 2 * (long) whole + (second ? 1 : 0);
			if (size || time.playing) {
				if (now != number) {
					length = pair * (second ? 1.0 - swing : swing) * 60.0 / bpm;
					const bool first = number == kNever && !time.playing;
					number = now;
					if (time.playing)
						position = now;
					tick(first ? kGather : kSettle);
				}
				own += dt * bpm / 60.0;
			}
			else
				number = kNever;
		}

		if (fire > 0.0 && (fire -= dt) <= 0.0)
			play();
		if (gap > 0.0)
			gap -= dt;
		else if (open && (left -= dt) <= 0.0)
			open = false;
	}

private:
	/** A chord comes together within this time: a hand never presses all the keys at once */
	static constexpr double kGather = 0.010;
	/** After a pulse: what sends the chord may be driven by the same pulse and answer a few samples later */
	static constexpr double kSettle = 0.001;
	static constexpr long kNever = -1000000000L;

	struct Note {
		float volts, velocity;
		int channel;  // -1: let go, but held on
	};
	Note notes[16];  // in the order they were pressed
	int rank[16] = {}, size = 0;
	unsigned down = 0;
	Settings s;
	double dt = 1.0 / 48000.0, own = 0.0, length = 0.125, sinceTick = 1e9, fire = 0.0, left = 0.0, gap = 0.0;
	long number = kNever, position = 0, next = 0, current = 0;
	int lastRandom = -1;
	bool open = false, ticked = false, tied = false, sounded = false;
	uint32_t seed = 0x2545f491u;

	static float safe(float v, float lo, float hi) { return std::isfinite(v) ? std::min(std::max(v, lo), hi) : 0.f; }

	void removeAt(int i) {
		for (; i + 1 < size; ++i)
			notes[i] = notes[i + 1];
		--size;
	}

	void keys(const float* v, const float* vel, unsigned gates) {
		const unsigned pressed = gates & ~down, released = down & ~gates;
		bool changed = pressed || released;
		if (released)
			for (int i = size - 1; i >= 0; --i)
				if (notes[i].channel >= 0 && (released >> notes[i].channel) & 1) {
					if (s.hold)
						notes[i].channel = -1;
					else
						removeAt(i);
				}
		// A new chord replaces the one held on, a key added to pressed ones joins them; without HOLD nothing stays
		if ((pressed && !(down & gates)) || !s.hold)
			for (int i = size - 1; i >= 0; --i)
				if (notes[i].channel < 0) {
					removeAt(i);
					changed = true;
				}
		if (pressed)
			for (int c = 0; c < 16; ++c)
				if ((pressed >> c) & 1) {
					const float pitch = safe(v[c], -8.f, 8.f);
					for (int i = size - 1; i >= 0; --i)
						if (notes[i].channel < 0 && std::fabs(notes[i].volts - pitch) < 1e-3f)
							removeAt(i);
					if (size == 16)
						removeAt(0);
					notes[size++] = {pitch, safe(vel[c], 0.f, 10.f), c};
				}
		down = gates;
		for (int i = 0; i < size; ++i)
			if (notes[i].channel >= 0) {
				const float pitch = safe(v[notes[i].channel], -8.f, 8.f);
				if (pitch != notes[i].volts) {
					notes[i].volts = pitch;
					changed = true;
				}
			}
		if (!changed)
			return;
		for (int i = 0; i < size; ++i) {
			int k = i;
			for (; k > 0 && notes[rank[k - 1]].volts > notes[i].volts; --k)
				rank[k] = rank[k - 1];
			rank[k] = i;
		}
	}

	void tick(double wait) {
		sinceTick = 0.0;
		current = position++;
		if (fire > 0.0)
			play();  // very fast clocks: the step before has not sounded yet
		fire = wait;
	}

	void play() {
		fire = 0.0;
		const Rhythm& r = kRhythms[std::min(std::max(s.rhythm, 0), kNumRhythms - 1)];
		sounded = size && r.steps[((current % r.length) + r.length) % r.length] == 'x';
		if (!sounded) {
			if (tied)
				open = tied = false;
			return;
		}
		const int octaves = std::min(std::max(s.octaves, 1), 4), mode = std::min(std::max(s.mode, 0), NUM_MODES - 1);
		const int total = size * octaves;
		const long k = next++;
		if (mode == CHORD) {
			channels = size;
			for (int i = 0; i < size; ++i)
				put(i, notes[rank[i]], (int) (k % octaves));
		}
		else {
			int i = orderOf(mode, total, k);
			if (mode == RANDOM && total > 1) {
				seed ^= seed << 13;
				seed ^= seed >> 17;
				seed ^= seed << 5;
				i = (int) (seed % (uint32_t) (total - 1));
				if (i >= lastRandom && lastRandom >= 0)
					++i;  // never the same one twice
				i = std::min(i, total - 1);
				lastRandom = i;
			}
			channels = 1;
			put(0, mode == PLAYED ? notes[i % size] : notes[rank[i % size]], i / size);
		}
		const float part = std::isfinite(s.gate) ? std::min(std::max(s.gate, 0.02f), 1.f) : 0.5f;
		const bool tie = part >= 0.995f;
		// The next note always gets a fresh edge, unless they are tied
		if (open && !tie)
			gap = 0.001;
		left = tie ? length * 1.1 + 0.01 : std::max(0.001, std::min(length * part, length - 0.002));
		open = true;
		tied = tie;
	}

	void put(int c, const Note& n, int octave) {
		volts[c] = n.volts + octave;
		velocity[c] = n.velocity;
	}
};

} // namespace arp
} // namespace jxmp
