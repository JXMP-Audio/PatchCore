/*
 * PatchCore, Editor song <-> Standard MIDI File (.mid), no Rack dependency.
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Export: format 1 at the song's 960 ticks per quarter. Track 0 holds the tempo and the time signature, then one MIDI
 * track per Editor track that has notes (its name, its notes on its channel).
 * Import: format 0 or 1, any ticks per quarter (scaled to 960). Each MIDI track and channel with notes becomes an
 * Editor track, in order, up to eight; the rest is counted as dropped. The first tempo is reported. Notes left
 * hanging (no note off) end where their MIDI track ends.
 */

#pragma once

#include "Song.hpp"

#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace pcsong {
namespace midifile {

// ---- writing

inline void put32(std::vector<uint8_t>& o, uint32_t v) {
	for (int s = 24; s >= 0; s -= 8)
		o.push_back((uint8_t) (v >> s));
}

inline void put16(std::vector<uint8_t>& o, uint16_t v) {
	o.push_back((uint8_t) (v >> 8));
	o.push_back((uint8_t) v);
}

/** A variable-length quantity (7 bits per byte, the high bit set on all but the last) */
inline void putVar(std::vector<uint8_t>& o, uint32_t v) {
	uint8_t buf[5];
	int n = 0;
	buf[n++] = v & 0x7f;
	while ((v >>= 7) != 0)
		buf[n++] = (uint8_t) (0x80 | (v & 0x7f));
	while (n > 0)
		o.push_back(buf[--n]);
}

inline void putChunk(std::vector<uint8_t>& o, const char* id, const std::vector<uint8_t>& body) {
	o.insert(o.end(), id, id + 4);
	put32(o, (uint32_t) body.size());
	o.insert(o.end(), body.begin(), body.end());
}

inline void putMeta(std::vector<uint8_t>& t, uint8_t type, const std::vector<uint8_t>& data) {
	putVar(t, 0);
	t.push_back(0xff);
	t.push_back(type);
	putVar(t, (uint32_t) data.size());
	t.insert(t.end(), data.begin(), data.end());
}

/** The song as a format 1 file; `bpm` and `beatsPerBar` go into track 0 */
inline std::vector<uint8_t> write(const Song& song, double bpm, int beatsPerBar) {
	std::vector<std::vector<uint8_t>> tracks;
	{
		std::vector<uint8_t> t;
		const uint32_t usPerQuarter = (uint32_t) (60000000.0 / std::max(1.0, bpm) + 0.5);
		putMeta(t, 0x51, {(uint8_t) (usPerQuarter >> 16), (uint8_t) (usPerQuarter >> 8), (uint8_t) usPerQuarter});
		putMeta(t, 0x58, {(uint8_t) std::max(1, std::min(32, beatsPerBar)), 2, 24, 8});
		putMeta(t, 0x2f, {});
		tracks.push_back(t);
	}
	for (int k = 0; k < kTracks; ++k) {
		const Track& tr = song.tracks[k];
		if (tr.notes.empty())
			continue;
		const int ch = std::max(0, std::min(15, tr.channel));
		// (tick, order, status, pitch, velocity): offs before ons at the same tick
		struct Ev {
			int64_t tick;
			int order;
			uint8_t status, d1, d2;
		};
		std::vector<Ev> evs;
		for (const Note& n : tr.notes) {
			const uint8_t p = (uint8_t) std::max(0, std::min(127, n.pitch));
			evs.push_back(Ev{std::max<int64_t>(0, n.start), 1, (uint8_t) (0x90 | ch), p, (uint8_t) std::max(1, std::min(127, n.vel))});
			evs.push_back(Ev{std::max<int64_t>(0, n.end()), 0, (uint8_t) (0x80 | ch), p, 0});
		}
		std::stable_sort(evs.begin(), evs.end(), [](const Ev& a, const Ev& b) {
			return a.tick != b.tick ? a.tick < b.tick : a.order < b.order;
		});
		std::vector<uint8_t> t;
		putMeta(t, 0x03, std::vector<uint8_t>(tr.name.begin(), tr.name.end()));
		int64_t at = 0;
		for (const Ev& e : evs) {
			putVar(t, (uint32_t) (e.tick - at));
			at = e.tick;
			t.push_back(e.status);
			t.push_back(e.d1);
			t.push_back(e.d2);
		}
		putMeta(t, 0x2f, {});
		tracks.push_back(t);
	}
	std::vector<uint8_t> out;
	std::vector<uint8_t> head;
	put16(head, 1);
	put16(head, (uint16_t) tracks.size());
	put16(head, (uint16_t) kPpq);
	putChunk(out, "MThd", head);
	for (const std::vector<uint8_t>& t : tracks)
		putChunk(out, "MTrk", t);
	return out;
}

// ---- reading

/** A track name from a file as valid UTF-8 of at most `maxChars` characters. Files often hold Latin-1 names or pad
 * them with zero bytes; a name that is not valid UTF-8 could not be saved with the patch (JSON drops it), and a cut by
 * bytes could split a character. Valid UTF-8 stays, any other byte is read as Latin-1, control bytes are dropped. */
inline std::string nameText(const std::string& s, size_t maxChars) {
	std::string out;
	size_t chars = 0;
	for (size_t i = 0; i < s.size() && chars < maxChars;) {
		const uint8_t c = (uint8_t) s[i];
		if (c < 0x20 || c == 0x7f) {
			++i;
			continue;
		}
		if (c < 0x80) {
			out += (char) c;
			++i;
			++chars;
			continue;
		}
		// A well-formed UTF-8 sequence (no overlong forms, no surrogates, at most U+10FFFF) is kept as it is
		size_t n = c >= 0xc2 && c <= 0xdf ? 2 : c >= 0xe0 && c <= 0xef ? 3 : c >= 0xf0 && c <= 0xf4 ? 4 : 0;
		if (n > 0 && i + n <= s.size()) {
			for (size_t k = 1; k < n; ++k)
				if (((uint8_t) s[i + k] & 0xc0) != 0x80)
					n = 0;
			if (n > 0) {
				const uint8_t c1 = (uint8_t) s[i + 1];
				if ((c == 0xe0 && c1 < 0xa0) || (c == 0xed && c1 > 0x9f) || (c == 0xf0 && c1 < 0x90) || (c == 0xf4 && c1 > 0x8f))
					n = 0;
			}
		}
		else
			n = 0;
		if (n > 0) {
			out.append(s, i, n);
			i += n;
		}
		else {
			out += (char) (0xc0 | (c >> 6));
			out += (char) (0x80 | (c & 0x3f));
			++i;
		}
		++chars;
	}
	return out;
}

struct Imported {
	bool ok = false;
	std::string error;
	Song song;
	double bpm = 0.0;  // the file's first tempo, 0 = none
	int beatsPerBar = 0;  // quarters in a bar of its first time signature, 0 = none or not a whole number of them
	int dropped = 0;   // MIDI tracks / channels with notes beyond the eighth Editor track
};

struct Reader {
	const std::vector<uint8_t>& d;
	size_t pos = 0;
	bool bad = false;

	explicit Reader(const std::vector<uint8_t>& data) : d(data) {}

	bool has(size_t n) const {
		return pos + n <= d.size();
	}
	uint8_t u8() {
		if (!has(1)) {
			bad = true;
			return 0;
		}
		return d[pos++];
	}
	uint32_t u32() {
		uint32_t v = 0;
		for (int i = 0; i < 4; ++i)
			v = (v << 8) | u8();
		return v;
	}
	uint16_t u16() {
		const uint16_t hi = u8();
		return (uint16_t) ((hi << 8) | u8());
	}
	uint32_t var() {
		uint32_t v = 0;
		for (int i = 0; i < 4; ++i) {
			const uint8_t b = u8();
			v = (v << 7) | (b & 0x7f);
			if (!(b & 0x80))
				return v;
		}
		bad = true;
		return v;
	}
};

inline Imported read(const std::vector<uint8_t>& data) {
	Imported r;
	bool signature = false;  // seen one
	Reader rd(data);
	if (data.size() < 14 || std::string(data.begin(), data.begin() + 4) != "MThd") {
		r.error = "not a MIDI file";
		return r;
	}
	rd.pos = 4;
	const uint32_t headLen = rd.u32();
	const int format = rd.u16();
	const int nTracks = rd.u16();
	const int division = rd.u16();
	if (division & 0x8000) {
		r.error = "SMPTE time in the file is not supported";
		return r;
	}
	if (format > 1) {
		r.error = "MIDI format 2 is not supported";
		return r;
	}
	const int ppq = std::max(1, division);
	rd.pos = 8 + headLen;

	// Notes per (MIDI track, channel), in the order they first appear
	struct Part {
		std::string name;
		int channel = 0;
		std::vector<Note> notes;
	};
	std::vector<std::pair<std::pair<int, int>, Part>> parts;
	auto partFor = [&](int track, int ch) -> Part& {
		for (auto& p : parts)
			if (p.first.first == track && p.first.second == ch)
				return p.second;
		parts.push_back({{track, ch}, Part()});
		parts.back().second.channel = ch;
		return parts.back().second;
	};
	auto scale = [&](int64_t t) -> int64_t { return (t * kPpq + ppq / 2) / ppq; };

	for (int ti = 0; ti < nTracks && rd.has(8); ++ti) {
		const std::string id(data.begin() + rd.pos, data.begin() + rd.pos + 4);
		rd.pos += 4;
		const uint32_t len = rd.u32();
		const size_t end = std::min(data.size(), rd.pos + len);
		if (id != "MTrk") {
			rd.pos = end;
			continue;
		}
		std::string trackName;
		std::map<std::pair<int, int>, std::vector<std::pair<int64_t, int>>> held;  // (ch, pitch) -> (start, vel)
		std::vector<std::pair<int, Note>> got;                                     // (channel, note)
		int64_t tick = 0;
		uint8_t status = 0;
		while (rd.pos < end && !rd.bad) {
			tick += rd.var();
			uint8_t b = rd.u8();
			if (b == 0xff) {
				const uint8_t type = rd.u8();
				const uint32_t n = rd.var();
				if (!rd.has(n)) {
					rd.bad = true;
					break;
				}
				if (type == 0x03 && trackName.empty())
					trackName.assign(data.begin() + rd.pos, data.begin() + rd.pos + n);
				if (type == 0x51 && n == 3 && r.bpm == 0.0) {
					const uint32_t us = ((uint32_t) data[rd.pos] << 16) | ((uint32_t) data[rd.pos + 1] << 8) | data[rd.pos + 2];
					if (us > 0)
						r.bpm = 60000000.0 / us;
				}
				if (type == 0x58 && n >= 2 && !signature) {
					signature = true;
					const int num = data[rd.pos], den = data[rd.pos + 1];
					if (den <= 5 && num * 4 % (1 << den) == 0 && num * 4 / (1 << den) <= 16)
						r.beatsPerBar = num * 4 / (1 << den);
				}
				rd.pos += n;
				if (type == 0x2f)
					break;
				continue;
			}
			if (b == 0xf0 || b == 0xf7) {
				rd.pos += rd.var();
				continue;
			}
			uint8_t d1;
			if (b & 0x80) {
				status = b;
				d1 = rd.u8();
			}
			else {
				d1 = b;  // running status
			}
			const int kind = status & 0xf0, ch = status & 0x0f;
			const bool twoBytes = kind != 0xc0 && kind != 0xd0;
			const uint8_t d2 = twoBytes ? rd.u8() : 0;
			const bool on = kind == 0x90 && d2 > 0;
			const bool off = kind == 0x80 || (kind == 0x90 && d2 == 0);
			if (on)
				held[{ch, d1 & 0x7f}].push_back({tick, d2 & 0x7f});
			else if (off) {
				std::vector<std::pair<int64_t, int>>& h = held[{ch, d1 & 0x7f}];
				if (!h.empty()) {
					const std::pair<int64_t, int> s = h.front();
					h.erase(h.begin());
					got.push_back({ch, Note{s.first, std::max<int64_t>(1, tick - s.first), d1 & 0x7f, std::max(1, s.second)}});
				}
			}
		}
		// Hanging notes end with the track
		for (auto& kv : held)
			for (const std::pair<int64_t, int>& s : kv.second)
				got.push_back({kv.first.first, Note{s.first, std::max<int64_t>(1, tick - s.first), kv.first.second, std::max(1, s.second)}});
		std::stable_sort(got.begin(), got.end(), [](const std::pair<int, Note>& a, const std::pair<int, Note>& b) {
			return a.second.start < b.second.start;
		});
		for (const std::pair<int, Note>& g : got) {
			Part& p = partFor(format == 0 ? 0 : ti, g.first);
			if (p.name.empty())
				p.name = trackName;
			Note n = g.second;
			const int64_t s = scale(n.start), e = scale(n.start + n.length);
			n.start = s;
			n.length = std::max<int64_t>(1, e - s);
			p.notes.push_back(n);
		}
		rd.pos = end;
	}
	if (rd.bad && parts.empty()) {
		r.error = "the file is damaged";
		return r;
	}
	int k = 0;
	for (auto& p : parts) {
		if (p.second.notes.empty())
			continue;
		if (k >= kTracks) {
			++r.dropped;
			continue;
		}
		Track& t = r.song.tracks[k];
		t.channel = p.second.channel;
		const std::string name = nameText(p.second.name, 24);
		if (!name.empty())
			t.name = name;
		t.notes = p.second.notes;
		t.sort();
		++k;
	}
	if (k == 0) {
		r.error = "no notes in the file";
		return r;
	}
	r.ok = true;
	return r;
}

/** The file an export writes: `path`, with .mid added when it has no such extension */
inline std::string midPath(const std::string& path) {
	std::string ext = path.size() >= 4 ? path.substr(path.size() - 4) : "";
	for (char& c : ext)
		c = c >= 'A' && c <= 'Z' ? (char) (c + 32) : c;
	return ext == ".mid" ? path : path + ".mid";
}

inline bool writeFile(const std::string& path, const std::vector<uint8_t>& bytes) {
	FILE* const f = std::fopen(path.c_str(), "wb");
	if (!f)
		return false;
	const bool ok = std::fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
	return std::fclose(f) == 0 && ok;
}

inline bool readFile(const std::string& path, std::vector<uint8_t>* bytes) {
	FILE* const f = std::fopen(path.c_str(), "rb");
	if (!f)
		return false;
	bytes->clear();
	uint8_t buf[65536];
	size_t n;
	while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0 && bytes->size() < (64u << 20))
		bytes->insert(bytes->end(), buf, buf + n);
	std::fclose(f);
	return true;
}

} // namespace midifile
} // namespace pcsong
