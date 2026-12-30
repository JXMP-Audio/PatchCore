/*
 * PatchCore frontend for DISTRHO Cardinal
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Preset browser: names, categories and searching. No Rack dependency.
 */

#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace patchcore_presets {

struct Preset {
	std::string path;      // the file
	std::string key;       // what favourites remember: the file name, "mine/" before the user's own
	std::string name, author, category, text;
	std::string play;      // how to play it: notes, mod wheel, velocity
	std::string manual;    // page in docs/manual/presets, "" = none
	bool mine = false, favourite = false;
};

/** "JXMP_-_Acid-Bass" → author "JXMP", name "Acid Bass"; "Night Song" → no author */
inline void nameFromFile(const std::string& stem, std::string& author, std::string& name) {
	const size_t split = stem.find("_-_");
	author = split == std::string::npos ? "" : stem.substr(0, split);
	name = split == std::string::npos ? stem : stem.substr(split + 3);
	for (char& c : author)
		if (c == '_')
			c = ' ';
	// Dashes stand for spaces in the files we ship; the user's own names stay as they were typed
	for (char& c : name)
		if (c == '_' || (c == '-' && split != std::string::npos))
			c = ' ';
}

/** A file name from what was typed: no separators or other characters a file system refuses, not hidden, not empty */
inline std::string fileFromName(const std::string& typed) {
	std::string s;
	for (const char c : typed)
		if ((unsigned char) c >= 32 && std::string("/\\:*?\"<>|").find(c) == std::string::npos)
			s += c;
	while (!s.empty() && (s[0] == ' ' || s[0] == '.'))
		s.erase(0, 1);
	while (!s.empty() && (s.back() == ' ' || s.back() == '.'))
		s.pop_back();
	return s.substr(0, 80);
}

inline std::string lower(std::string s) {
	for (char& c : s)
		c = (char) std::tolower((unsigned char) c);
	return s;
}

/** Every word is somewhere in the name, author, category or description */
inline bool matches(const Preset& p, const std::string& search) {
	const std::string all = lower(p.name + " " + p.author + " " + p.category + " " + p.text);
	const std::string s = lower(search);
	size_t i = 0;
	while (i < s.size()) {
		size_t end = s.find(' ', i);
		if (end == std::string::npos)
			end = s.size();
		if (end > i && all.find(s.substr(i, end - i)) == std::string::npos)
			return false;
		i = end + 1;
	}
	return true;
}

static const char* const kAll = "All";
static const char* const kFavourites = "Favourites";
static const char* const kMine = "My presets";
static const char* const kExamples = "Community";
static const char* const kEffects = "Effects";

/** Where the browser runs: the app, PatchCore in a DAW (no audio inputs) or PatchCore FX */
enum class Host { App, Instrument, Effect };

/** Ours, then the user's, then the examples of others, each by name. Effects need a sound to work on: PatchCore as an
 *  instrument leaves them out, PatchCore FX puts them first. */
inline void arrange(std::vector<Preset>& presets, const Host host) {
	if (host == Host::Instrument)
		presets.erase(std::remove_if(presets.begin(), presets.end(), [](const Preset& p) { return p.category == kEffects; }), presets.end());
	const auto group = [host](const Preset& p) {
		return p.mine ? 2 : p.category == kExamples ? 3 : host == Host::Effect && p.category == kEffects ? 0 : 1;
	};
	std::sort(presets.begin(), presets.end(), [&](const Preset& a, const Preset& b) {
		return group(a) != group(b) ? group(a) < group(b) : lower(a.name) < lower(b.name);
	});
}

/** The categories that have something in them, in a fixed order (effects first in PatchCore FX); unknown ones before the examples */
inline std::vector<std::string> categories(const std::vector<Preset>& presets, const Host host = Host::App) {
	static const char* const order[] = {"Bass", "Lead", "Keys", "Bells", "Plucked", "Strings", "Brass", "Pad", "Effects", "Generative", "Songs"};
	std::vector<std::string> out = {kAll, kFavourites, kMine};
	auto has = [&](const std::string& c) {
		return std::any_of(presets.begin(), presets.end(), [&](const Preset& p) { return p.category == c; });
	};
	auto listed = [&](const std::string& c) { return std::find(out.begin(), out.end(), c) != out.end(); };
	if (host == Host::Effect && has(kEffects))
		out.push_back(kEffects);
	for (const char* const c : order)
		if (has(c) && !listed(c))
			out.push_back(c);
	for (const Preset& p : presets)
		if (p.category != kExamples && !listed(p.category))
			out.push_back(p.category);
	if (has(kExamples))
		out.push_back(kExamples);
	return out;
}

inline bool inCategory(const Preset& p, const std::string& category) {
	return category == kAll || (category == kFavourites ? p.favourite : p.category == category);
}

/** Indices to show. A search looks everywhere, whatever the category. */
inline std::vector<int> filter(const std::vector<Preset>& presets, const std::string& category, const std::string& search) {
	const bool everywhere = !search.empty();
	std::vector<int> out;
	for (size_t i = 0; i < presets.size(); ++i)
		if ((everywhere || inCategory(presets[i], category)) && matches(presets[i], search))
			out.push_back((int) i);
	return out;
}

} // namespace patchcore_presets
