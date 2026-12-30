/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-LOOP: records a loop, plays it round and round, adds layers, takes the last one back. On a grid of bars it starts
 * and ends on them and stays on them. No Rack dependency.
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace jxmp {
namespace looper {

/** ARMED: waits for the bar to record; ENDING: records until the next bar; CUED: waits for the bar to play */
enum State { EMPTY, ARMED, RECORD, ENDING, PLAY, STOP, CUED };

constexpr float kSeconds = 60.f;

struct Settings {
	float keep = 1.f;          // what is left of the loop after one round of overdubbing
	int bars = 0;              // the recording ends by itself after so many; 0 = when told
	double barFrames = 0.0;    // length of a bar where there is no grid
	bool half = false, reverse = false;
};

struct Grid {
	bool on = false, line = false;  // bars are known; one starts with this sample
};

class Looper {
public:
	Looper() {}
	~Looper() { release(); }
	Looper(const Looper&) = delete;
	Looper& operator=(const Looper&) = delete;

	/** Makes the memory. The system hands it out only as it is written to, so an empty looper takes none. */
	void setRate(float rate) {
		if (rate == fs && now[0])
			return;
		std::vector<float> keep[2];
		const float ratio = fs / rate;
		if (now[0] && len)
			for (int c = 0; c < 2; ++c)
				keep[c].assign(now[c], now[c] + len);
		const int lines = loopLines;
		release();
		fs = rate;
		most = (long) (kSeconds * fs);
		for (int c = 0; c < 2; ++c) {
			now[c] = (float*) std::calloc(most, sizeof(float));
			before[c] = (float*) std::calloc(most, sizeof(float));
		}
		fade = std::min((long) kFade, std::max(16L, (long) (0.005f * fs)));
		if (!keep[0].empty())
			load(keep[0], keep[1], ratio, lines, true);
	}

	// ---- buttons ----
	void record() {
		switch (what) {
		case EMPTY:
			if (gridOn)
				what = ARMED;
			else
				begin();
			break;
		case ARMED: what = EMPTY; break;
		case RECORD: finish(); break;
		case PLAY: dub = !dub; break;
		case STOP:
			play();
			dub = true;
			break;
		default: break;
		}
	}
	void play() {
		switch (what) {
		case ARMED: what = EMPTY; break;
		case RECORD: finish(); break;
		case PLAY:
			dub = false;
			what = STOP;
			head.to = 0.f;
			break;
		case CUED:
			dub = false;
			what = STOP;
			break;
		case STOP:
			if (gridOn && loopLines)
				what = CUED;
			else
				start();
			break;
		default: break;
		}
	}
	/** The last layer goes; once more and it is back. After CLEAR: the loop is back. */
	void undo() {
		if (what == EMPTY && lost) {
			++changes;
			len = lost;
			lost = 0;
			what = STOP;
			play();
		}
		else if (canUndo && (what == PLAY || what == STOP || what == CUED)) {
			dub = false;
			undoWanted = !undoWanted;
		}
	}
	void clear() {
		++changes;
		if (what != RECORD && what != ENDING && len)
			lost = len;
		if (what == PLAY)
			swapHeads();
		head.to = head.gain = 0.f;
		what = EMPTY;
		dub = undoWanted = canUndo = false;
		dubGain = 0.f;
		sweeping = NONE;
		len = 0;
	}

	State state() const { return what; }
	bool dubbing() const { return dub; }
	bool undoable() const { return canUndo || (what == EMPTY && lost); }
	/** Frames; while it records, so far */
	long length() const { return what == RECORD || what == ENDING ? rec : len; }
	long position() const { return what == RECORD || what == ENDING ? rec : (long) head.pos; }
	int bars() const { return loopLines; }
	/** Changes with everything that changes the sound of the loop */
	int version() const { return changes; }
	bool playing() const { return what == PLAY || what == CUED; }
	const float* data(int side) const { return now[side]; }
	/** A round begins with this sample */
	bool started() const { return round; }

	/** Puts a loop in (nothing may play meanwhile); `ratio` = its rate against this one's */
	void load(const std::vector<float>& l, const std::vector<float>& r, double ratio, int lines, bool playing) {
		clear();
		lost = 0;
		if (l.empty() || r.size() < l.size() || !now[0] || !(ratio > 0.0))
			return;
		len = std::min(most, (long) std::lround(l.size() / ratio));
		for (long i = 0; i < len; ++i) {
			const double at = i * ratio;
			const size_t a = std::min((size_t) at, l.size() - 1), b = (a + 1) % l.size();
			const float t = (float) (at - (double) a);
			now[0][i] = l[a] + (l[b] - l[a]) * t;
			now[1][i] = r[a] + (r[b] - r[a]) * t;
		}
		if (len < 2 * fade) {
			len = 0;
			return;
		}
		loopLines = lines;
		what = STOP;
		if (playing)
			what = CUED;
	}

	void process(float inL, float inR, const Settings& s, const Grid& g, float* outL, float* outR) {
		const float in[2] = {safe(inL), safe(inR)};
		*outL = *outR = 0.f;
		round = false;
		if (!now[0])
			return;

		if (g.on && !gridOn)
			lines = 1 << 20;  // whatever bar comes first is the start
		gridOn = g.on;
		sinceLine += 1;
		turn(s);

		if (g.line) {
			barLength = sinceLine;
			sinceLine = 0;
			++lines;
			if (what == ARMED)
				begin();
			else if (what == ENDING || (what == RECORD && s.bars && lines >= s.bars))
				end(rec, 0, lines);
			else if (what == CUED)
				start();
			else if (what == PLAY && loopLines && lines >= loopLines * (half ? 2 : 1)) {
				lines = 0;
				const long first = reverse ? len - 1 : 0, off = std::labs((long) head.pos - first);
				if (held || std::min(off, len - off) > kNear)
					jump(first);
				held = false;
				round = true;
			}
		}
		else if (!g.on) {
			if (what == ARMED)
				begin();
			else if (what == ENDING)
				end(rec, 0, lines);
			else if (what == CUED || held) {
				held = false;
				start();
			}
		}

		if (what == RECORD || what == ENDING) {
			for (int c = 0; c < 2; ++c)
				now[c][rec] = in[c];
			if (++rec >= most || (!g.on && s.bars && s.barFrames > 0.0 && rec >= std::lround(s.bars * s.barFrames)))
				end(rec, 0, 0);
		}
		else {
			for (int c = 0; c < 2; ++c)
				ahead[c][aheadAt] = in[c];
			aheadAt = (aheadAt + 1) % fade;
		}

		layers();
		float out[2] = {};
		sound(old, out);
		if (what == PLAY && !held && len) {
			const long i = (long) head.pos;
			sound(head, out);
			write(i, in, s);
			head.pos += speed();
			if (head.pos >= len || head.pos < 0.0)
				wrap();
		}
		else
			sound(head, out);
		*outL = out[0];
		*outR = out[1];
	}

private:
	static constexpr int kFade = 1024;
	/** As near to the bar as this is on it: nothing jumps */
	static constexpr long kNear = 32;

	struct Head {
		double pos = 0.0, rate = 1.0;
		float gain = 0.f, to = 0.f, quick = 1.f;
		long length = 0;
		bool past = false;  // reads what was there before the last layer
	};

	float fs = 48000.f;
	long most = 0, len = 0, lost = 0, rec = 0, fade = 240, sinceLine = 0, barLength = 0;
	float *now[2] = {}, *before[2] = {};
	float ahead[2][kFade] = {};  // what came just before the recording
	long aheadAt = 0;
	State what = EMPTY;
	Head head, old;
	int lines = 0, loopLines = 0, changes = 0;
	bool gridOn = false, half = false, reverse = false, held = false, round = false;

	// Layers: before the first new one is written, the loop is copied, always ahead of the head; undo swaps the two
	enum Sweep { NONE, COPY, SWAP };
	bool dub = false, writing = false, undoWanted = false, canUndo = false;
	float dubGain = 0.f, sum[2] = {};
	int summed = 0;
	long writeAt = -1, sweepAt = 0, sweepLeft = 0;
	Sweep sweeping = NONE;

	static float safe(float v) { return std::isfinite(v) ? std::min(std::max(v, -20.f), 20.f) : 0.f; }
	double speed() const { return (half ? 0.5 : 1.0) * (reverse ? -1.0 : 1.0); }

	void release() {
		for (int c = 0; c < 2; ++c) {
			std::free(now[c]);
			std::free(before[c]);
			now[c] = before[c] = nullptr;
		}
		len = lost = 0;
		what = EMPTY;
	}

	void begin() {
		what = RECORD;
		rec = 0;
		lines = 0;
		lost = 0;
		canUndo = undoWanted = dub = false;
		sinceLine = 0;
	}

	/** Told to end: on the grid that is the bar that has just gone, or the next one */
	void finish() {
		if (gridOn) {
			if (lines >= 1 && sinceLine + 1 < barLength / 4)
				end(rec - (sinceLine + 1), sinceLine + 1, lines);
			else
				what = ENDING;
		}
		else
			end(rec, 0, 0);
	}

	void end(long frames, long at, int bars) {
		if (frames < 2 * fade) {
			what = EMPTY;
			return;
		}
		++changes;
		len = frames;
		loopLines = bars;
		// The end goes over into what came before the start, so the start itself stays as sharp as it was played
		for (long i = 0; i < fade; ++i)
			for (int c = 0; c < 2; ++c) {
				float& v = now[c][len - fade + i];
				float t = (i + 1.f) / (fade + 1.f);
				t *= t * (3.f - 2.f * t);
				v += (ahead[c][(aheadAt + i) % fade] - v) * t;
			}
		what = PLAY;
		lines = 0;
		held = false;
		head = Head();
		old.to = 0.f;
		start(at);
		if (reverse)
			head.pos = len - 1 - at;
	}

	void start(long at = 0) {
		what = PLAY;
		held = false;
		lines = 0;
		round = at == 0;
		swapHeads();
		head = Head();
		head.pos = reverse ? len - 1 - at : at;
		head.length = len;
		head.to = 1.f;
		head.quick = 2.5f;  // 2 ms: a hit on the first beat stays a hit
	}

	void swapHeads() {
		old = head;
		old.to = 0.f;
		old.quick = 1.f;
		old.rate = speed();
		old.length = len;
	}

	void jump(double to) {
		swapHeads();
		head.pos = std::min(std::max(to, 0.0), (double) len - 1e-6);
		head.gain = 0.f;
		head.to = head.quick = 1.f;
		head.length = len;
	}

	/** HALF and REVERSE go to where the loop would be by now, had it always run that way */
	void turn(const Settings& s) {
		if (s.half == half && s.reverse == reverse)
			return;
		const double was = speed();
		double at = head.pos;
		if (s.reverse != reverse)
			at = len - at;
		if (s.half != half) {
			double gone = s.reverse ? len - at : at;
			if (s.half)
				gone *= 0.5;
			else {
				gone *= 2.0;
				if (gone >= len)
					gone -= len;
				if (loopLines)
					lines %= loopLines;
			}
			at = s.reverse ? len - gone : gone;
		}
		if (what == PLAY && !held && len) {
			jump(at);
			old.rate = was;
		}
		half = s.half;
		reverse = s.reverse;
	}

	void wrap() {
		head.pos += head.pos < 0.0 ? len : -len;
		head.pos = std::min(std::max(head.pos, 0.0), (double) len - 1e-6);
		if (gridOn && loopLines) {
			// The bar comes any moment now, or the tempo has become slower: then it is silent until there
			const int need = loopLines * (half ? 2 : 1);
			const bool soon = lines >= need - 1 && sinceLine >= barLength - 2 * kNear, justGone = lines == 0 && sinceLine <= 2 * kNear;
			if (!soon && !justGone) {
				held = true;
				swapHeads();
				head.gain = head.to = 0.f;
			}
			return;  // the bar itself is the start of the round
		}
		round = true;
	}

	void sound(Head& h, float* out) {
		if (h.gain != h.to) {
			const float step = h.quick / fade;
			h.gain = h.gain < h.to ? std::min(h.to, h.gain + step) : std::max(h.to, h.gain - step);
		}
		if (h.gain <= 0.f || h.length <= 0)
			return;
		const long a = std::min((long) h.pos, h.length - 1), b = a + 1 < h.length ? a + 1 : 0;
		const float t = (float) (h.pos - (double) a);
		for (int c = 0; c < 2; ++c) {
			const float* const from = h.past ? before[c] : now[c];
			out[c] += h.gain * h.gain * (3.f - 2.f * h.gain) * (t > 0.f ? from[a] + (from[b] - from[a]) * t : from[a]);
		}
		if (&h == &old || what != PLAY) {
			h.pos += &h == &old ? h.rate : speed();
			if (h.pos >= h.length)
				h.pos -= h.length;
			if (h.pos < 0.0)
				h.pos += h.length;
		}
	}

	/** What waits to happen to the layers, and the sweep through the loop that does it */
	void layers() {
		if (!len || what == RECORD || what == ENDING)
			return;
		if (sweeping == NONE) {
			if (undoWanted && dubGain <= 0.f) {
				undoWanted = false;
				++changes;
				sweep(SWAP);
				if (what == PLAY) {
					const double at = head.pos;
					jump(at);
					old.past = true;
				}
			}
			else if (dub && !writing && what == PLAY && !held) {
				writing = true;
				writeAt = -1;
				summed = 0;
				canUndo = true;
				sweep(COPY);
			}
		}
		if (sweeping != NONE) {
			for (int i = 0; i < 128 && sweepLeft > 0; ++i, --sweepLeft) {
				for (int c = 0; c < 2; ++c) {
					if (sweeping == COPY)
						before[c][sweepAt] = now[c][sweepAt];
					else
						std::swap(before[c][sweepAt], now[c][sweepAt]);
				}
				sweepAt += reverse ? -1 : 1;
				if (sweepAt >= len)
					sweepAt = 0;
				if (sweepAt < 0)
					sweepAt = len - 1;
			}
			if (sweepLeft <= 0)
				sweeping = NONE;
		}
	}
	void sweep(Sweep kind) {
		sweeping = kind;
		sweepAt = std::min((long) head.pos, len - 1);
		sweepLeft = len;
	}

	/** Adds the input where the head is. At half speed two samples fall into one place: their middle. */
	void write(long at, const float* in, const Settings& s) {
		const float target = dub && writing ? 1.f : 0.f;
		if (dubGain != target)
			dubGain = dubGain < target ? std::min(target, dubGain + 1.f / fade) : std::max(target, dubGain - 1.f / fade);
		if (!writing)
			return;
		if (at != writeAt) {
			commit(s);
			writeAt = at;
		}
		sum[0] += in[0];
		sum[1] += in[1];
		++summed;
		if (!dub && dubGain <= 0.f) {
			writing = false;
			++changes;
			summed = 0;
			sum[0] = sum[1] = 0.f;
		}
	}
	void commit(const Settings& s) {
		if (summed && writeAt >= 0 && writeAt < len) {
			const float in = dubGain * dubGain * (3.f - 2.f * dubGain), keep = 1.f - in * (1.f - std::min(std::max(s.keep, 0.f), 1.f));
			for (int c = 0; c < 2; ++c)
				now[c][writeAt] = safe(now[c][writeAt] * keep + sum[c] / summed * in);
		}
		summed = 0;
		sum[0] = sum[1] = 0.f;
	}
};

} // namespace looper
} // namespace jxmp
