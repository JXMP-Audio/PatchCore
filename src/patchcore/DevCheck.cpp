/*
 * PatchCore frontend for DISTRHO Cardinal
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

// PATCHCORE_DEV_CHECK=1: a self-check of every JXMP module before a release. Each model gets a module and its panel;
// the log lists params and ports without a widget or without a name / description, widgets for ids that do not
// exist, and controls that overlap each other or stick out of the panel (front and back checked separately).
// Then the app closes. Nothing is added to the rack.
// PATCHCORE_DEV_CHECK_SEED and _RATE: another run of the random part, at another sample rate;
// _ONLY=<slug>: one model.

#include <app/ModuleWidget.hpp>
#include <app/ParamWidget.hpp>
#include <app/PortWidget.hpp>
#include <context.hpp>
#include <engine/Engine.hpp>
#include <logger.hpp>
#include <asset.hpp>
#include <plugin.hpp>
#include <system.hpp>
#include <window/Window.hpp>

#include <chrono>
#include <cstdlib>
#include <map>
#include <cmath>
#include <random>
#include <string>
#include <vector>

#include "PatchCore.hpp"

namespace rack {
namespace asset {
std::string patchesPath();  // CardinalCommon.cpp
}
namespace patchcore {

namespace {

struct Item {
	std::string what;
	math::Rect box;
};

/** Widget boxes shrunk a little: touching edges are fine, real overlaps are not */
bool overlaps(const math::Rect& a, const math::Rect& b) {
	const float m = 1.f;
	return a.pos.x + m < b.pos.x + b.size.x - m && b.pos.x + m < a.pos.x + a.size.x - m && a.pos.y + m < b.pos.y + b.size.y - m &&
	       b.pos.y + m < a.pos.y + a.size.y - m;
}

/** Saving and loading: toJson of a module with moved knobs, fromJson into a fresh module, toJson again: the two
must match (anything the module forgets to load shows up here) */
int roundTrip(plugin::Model* model, engine::Module* module) {
	for (int i = 0; i < (int) module->params.size(); ++i)
		if (engine::ParamQuantity* const pq = module->paramQuantities[i])
			pq->setScaledValue(0.37f);
	json_t* const a = module->toJson();
	engine::Module* const copy = model->createModule();
	copy->id = module->id;
	copy->fromJson(a);
	json_t* const b = copy->toJson();
	char* const sa = json_dumps(a, JSON_SORT_KEYS | JSON_COMPACT);
	char* const sb = json_dumps(b, JSON_SORT_KEYS | JSON_COMPACT);
	const bool same = sa && sb && std::string(sa) == std::string(sb);
	if (!same)
		WARN("DEV CHECK %s: save/load differs:\n  saved  %s\n  loaded %s", model->slug.c_str(), sa ? sa : "", sb ? sb : "");
	free(sa);
	free(sb);
	json_decref(a);
	json_decref(b);
	delete copy;
	return same ? 0 : 1;
}


/** The patches we ship: every module exists, every cable goes to a port that exists */
int checkPatches() {
	int problems = 0;
	std::vector<std::string> files;
	for (const std::string& f : system::getEntries(asset::patchesPath()))
		if (system::getFilename(f).compare(0, 5, "jxmp-") == 0 && system::getExtension(f) == ".vcv")
			files.push_back(f);
	if (plugin::Plugin* const p = plugin::getPlugin("JXMP"))
		for (const std::string& dir : system::getEntries(system::join(p->path, "res/tutorials")))
			if (system::isFile(system::join(dir, "start.vcv")))
				files.push_back(system::join(dir, "start.vcv"));
	for (const std::string& f : files) {
		json_error_t err;
		json_t* root = json_load_file(f.c_str(), 0, &err);
		// A patch saved by Rack is an archive (zstd tar) with patch.json inside: unpack it to a temporary folder
		if (!root) {
			const std::string tmp = asset::user("devcheck-unpack");
			try {
				system::removeRecursively(tmp);
				system::createDirectories(tmp);
				system::unarchiveToDirectory(f, tmp);
				root = json_load_file(system::join(tmp, "patch.json").c_str(), 0, &err);
			}
			catch (Exception& e) {
			}
			system::removeRecursively(tmp);
		}
		if (!root) {
			WARN("DEV CHECK patch %s: %s", f.c_str(), err.text);
			++problems;
			continue;
		}
		std::map<int64_t, engine::Module*> mods;
		json_t* const modules = json_object_get(root, "modules");
		for (size_t i = 0; i < json_array_size(modules); ++i) {
			json_t* const m = json_array_get(modules, i);
			const char* const ps = json_string_value(json_object_get(m, "plugin"));
			const char* const ms = json_string_value(json_object_get(m, "model"));
			plugin::Model* const model = ps && ms ? plugin::getModel(ps, ms) : nullptr;
			if (model == nullptr) {
				WARN("DEV CHECK patch %s: no module %s/%s", system::getFilename(f).c_str(), ps ? ps : "?", ms ? ms : "?");
				++problems;
				continue;
			}
			mods[json_integer_value(json_object_get(m, "id"))] = model->createModule();
		}
		json_t* const cables = json_object_get(root, "cables");
		for (size_t i = 0; i < json_array_size(cables); ++i) {
			json_t* const c = json_array_get(cables, i);
			const int64_t om = json_integer_value(json_object_get(c, "outputModuleId"));
			const int64_t im = json_integer_value(json_object_get(c, "inputModuleId"));
			const int oid = (int) json_integer_value(json_object_get(c, "outputId"));
			const int iid = (int) json_integer_value(json_object_get(c, "inputId"));
			if (!mods.count(om) || !mods.count(im) || oid < 0 || oid >= (int) mods[om]->outputs.size() || iid < 0 ||
			    iid >= (int) mods[im]->inputs.size()) {
				WARN("DEV CHECK patch %s: cable %d points at a missing module or port", system::getFilename(f).c_str(), (int) i);
				++problems;
			}
		}
		INFO("DEV CHECK patch %s: %d module(s), %d cable(s)", system::getFilename(f).c_str(), (int) mods.size(),
		     (int) json_array_size(cables));
		// Freed: a one-per-project module (JX-CONSOLE, JX-EDIT) left alive would stay the project's one, and the
		// module checks below would then test a silent second console
		for (auto& kv : mods)
			delete kv.second;
		json_decref(root);
	}
	return problems;
}


/** What the module costs in everyday use, in % of a core at 48 kHz: default knobs, every socket patched with a slow wave,
one voice or eight; and with nothing patched. The best of five short runs, so other programs disturb it little. */
void loadOf(plugin::Model* model) {
	double load[3];
	for (int k = 0; k < 3; ++k) {
		engine::Module* const module = model->createModule();
		const int voices = k == 0 ? 0 : k == 1 ? 1 : 8;
		engine::Module::SampleRateChangeEvent src;
		src.sampleRate = 48000.f;
		src.sampleTime = 1.f / 48000.f;
		module->onSampleRateChange(src);
		engine::Module::ProcessArgs args;
		args.sampleRate = src.sampleRate;
		args.sampleTime = src.sampleTime;
		args.frame = 0;
		for (engine::Input& in : module->inputs)
			in.channels = voices;
		for (engine::Output& out : module->outputs)
			out.channels = voices ? 1 : 0;
		double best = INFINITY;
		for (int run = 0; run < 5; ++run) {
			const int frames = 4800;
			const auto t0 = std::chrono::steady_clock::now();
			for (int n = 0; n < frames; ++n, ++args.frame) {
				const float v = (float) (args.frame % 24000) / 24000.f * 2.f - 1.f;
				for (engine::Input& in : module->inputs)
					for (int c = 0; c < voices; ++c)
						in.voltages[c] = v + 0.1f * c;
				module->process(args);
			}
			best = std::min(best, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / (frames / 48000.0));
		}
		load[k] = best * 100.0;
		delete module;
	}
	INFO("DEV LOAD %-12s unpatched %6.3f %%  1 voice %6.3f %%  8 voices %6.3f %%", model->slug.c_str(), load[0], load[1], load[2]);
}


/** One value somewhere in `j` turned into nonsense: what a damaged or hand-edited patch may hold */
json_t* spoil(json_t* const j, std::mt19937& rng, const float chance) {
	std::uniform_real_distribution<float> unit(0.f, 1.f);
	if (unit(rng) < chance) {
		switch (rng() % 9) {
			case 0: return json_null();
			case 1: return json_string("nonsense");
			case 2: return json_integer(-1);
			case 3: return json_integer(2147483647);
			case 4: return json_integer(-9000000000000000000LL);
			case 5: return json_real(1e300);
			case 6: return json_real(-1e-300);
			case 7: return json_array();
			default: return json_object();
		}
	}
	if (json_is_object(j)) {
		json_t* const out = json_object();
		const char* key;
		json_t* v;
		json_object_foreach(j, key, v) json_object_set_new(out, key, spoil(v, rng, chance));
		return out;
	}
	if (json_is_array(j)) {
		json_t* const out = json_array();
		for (size_t i = 0; i < json_array_size(j); ++i) {
			json_array_append_new(out, spoil(json_array_get(j, i), rng, chance));
			if (unit(rng) < chance)
				for (int k = 0; k < 70; ++k)  // far more than there should be
					json_array_append_new(out, json_deep_copy(json_array_get(j, i)));
		}
		return out;
	}
	return json_deep_copy(j);
}

/** Loading damaged data: the module neither crashes nor gives NaN afterwards */
int damagedData(plugin::Model* model, engine::Module* module, const unsigned seed, const float fs) {
	json_t* const good = module->dataToJson();
	if (!good)
		return 0;
	std::mt19937 rng(seed);
	int problems = 0;
	for (int round = 0; round < 60; ++round) {
		// PATCHCORE_DEV_CHECK_GOOD: the same with undamaged data (is it the data, or making and deleting modules?)
		json_t* const bad = spoil(good, rng, std::getenv("PATCHCORE_DEV_CHECK_GOOD") ? 0.f : round % 3 == 0 ? 0.02f : round % 3 == 1 ? 0.1f : 0.4f);
		engine::Module* const m = model->createModule();
		engine::Module::SampleRateChangeEvent src;
		src.sampleRate = fs;
		src.sampleTime = 1.f / fs;
		m->onSampleRateChange(src);
		if (json_is_object(bad))
			m->dataFromJson(bad);
		engine::Module::ProcessArgs args;
		args.sampleRate = fs;
		args.sampleTime = 1.f / fs;
		for (engine::Input& in : m->inputs)
			in.channels = 1;
		for (engine::Output& out : m->outputs)
			out.channels = 1;
		bool finite = true;
		for (int n = 0; n < 2000; ++n) {
			args.frame = n;
			for (engine::Input& in : m->inputs)
				in.voltages[0] = n / 100 % 2 ? 5.f : 0.f;
			m->process(args);
			for (engine::Output& out : m->outputs)
				for (int c = 0; c < out.getChannels(); ++c)
					finite = finite && std::isfinite(out.voltages[c]);
		}
		json_t* const again = m->dataToJson();
		if (!finite) {
			char* const text = json_dumps(bad, JSON_COMPACT | JSON_ENCODE_ANY);
			WARN("DEV CHECK %s: NaN after loading damaged data %.600s", model->slug.c_str(), text ? text : "?");
			std::free(text);
			++problems;
		}
		json_decref(again);
		delete m;
		json_decref(bad);
	}
	json_decref(good);
	return problems;
}


/** The DSP under random inputs and knob positions: outputs finite and below 20 V, a NaN burst at the inputs does not
stick, and the CPU time per sample. The module is not in the engine: process() is called directly. */
int fuzz(plugin::Model* model, engine::Module* module, const unsigned seed, const float fs) {
	int problems = 0;
	auto report = [&](const std::string& msg) {
		WARN("DEV CHECK %s: DSP: %s", model->slug.c_str(), msg.c_str());
		++problems;
	};
	engine::Module::SampleRateChangeEvent src;
	src.sampleRate = fs;
	src.sampleTime = 1.f / fs;
	module->onSampleRateChange(src);
	engine::Module::ProcessArgs args;
	args.sampleRate = fs;
	args.sampleTime = 1.f / fs;
	std::mt19937 rng(seed);
	std::uniform_real_distribution<float> volts(-10.f, 10.f), unit(0.f, 1.f);
	const int nIn = (int) module->inputs.size(), nOut = (int) module->outputs.size();
	std::vector<bool> badOut(nOut, false), hugeOut(nOut, false);

	// Every output as if patched (an unpatched one has 0 channels, and its voltages would never be looked at)
	for (int o = 0; o < nOut; ++o)
		if (module->outputs[o].channels == 0)
			module->outputs[o].channels = 1;
	auto randomize = [&](bool nan) {
		for (int i = 0; i < nIn; ++i) {
			const int ch = unit(rng) < 0.3f ? 0 : 1 + (int) (unit(rng) * 15.99f);
			// Directly, as a cable would: setChannels() does nothing on an unpatched port (0 channels)
			module->inputs[i].channels = ch;
			// The engine leaves 0 V on channels without a cable; a NaN from the burst must not stay there
			for (int c = 0; c < engine::PORT_MAX_CHANNELS; ++c)
				module->inputs[i].voltages[c] = 0.f;
			for (int c = 0; c < ch; ++c)
				module->inputs[i].setVoltage(nan && unit(rng) < 0.5f ? NAN : volts(rng), c);
		}
	};
	int maxVoices = 1, lastVoices = 1, voicesNow = 1;
	const auto t0 = std::chrono::steady_clock::now();
	const int total = (int) fs * 2;
	for (int n = 0; n < total; ++n) {
		args.frame = n;
		if (n % 4800 == 0) {
			// New knob positions and new input patterns, ten times a second
			for (int i = 0; i < (int) module->params.size(); ++i) {
				engine::ParamQuantity* const pq = module->paramQuantities[i];
				if (pq != nullptr)
					pq->setScaledValue(unit(rng));
			}
			randomize(false);
			lastVoices = voicesNow;
		}
		else if (n % 7 == 0) {
			for (int i = 0; i < nIn; ++i)
				for (int c = 0; c < module->inputs[i].getChannels(); ++c)
					module->inputs[i].setVoltage(volts(rng), c);
		}
		module->process(args);
		// Inputs are up to ±10 V on up to 16 voices: a module that sums a poly cable (an effect's stereo input) may
		// go as far as the voices add up; a product of two ±10 V inputs reaches 20 V (ring: A × B / 5)
		int voices = 1;
		for (int i = 0; i < nIn; ++i)
			voices = std::max(voices, module->inputs[i].getChannels());
		maxVoices = std::max(maxVoices, voices);
		voicesNow = voices;
		// A delay line still holds what more voices played a moment ago
		const float limit = 20.5f * std::max(voices, lastVoices);
		for (int o = 0; o < nOut; ++o) {
			for (int c = 0; c < module->outputs[o].getChannels(); ++c) {
				const float v = module->outputs[o].getVoltage(c);
				if (!std::isfinite(v))
					badOut[o] = true;
				else if (std::fabs(v) > limit)
					hugeOut[o] = true;
			}
		}
	}
	const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
	for (int o = 0; o < nOut; ++o) {
		const std::string name = module->outputInfos[o] ? module->outputInfos[o]->name : "?";
		if (badOut[o])
			report("output " + name + " gave NaN/Inf from finite inputs");
		if (hugeOut[o])
			report("output " + name + " went past ±20 V per patched voice");
	}
	// CPU: one module should use well under 1 % of a core per channel set (2 s of audio here)
	const double load = seconds / 2.0 * 100.0;
	INFO("DEV CHECK %s: DSP load %.2f %% of a core (random polyphony)", model->slug.c_str(), load);
	// About 1 % of a core per voice of random input is fine (oversampled shapers, 7-voice unison VCO)
	if (fs == 48000.f && load > 2.0 + 1.0 * maxVoices)
		report(string::f("heavy: %.1f %% of a core", load));

	// A NaN burst, then finite inputs again, with the default and four random knob settings. After a second the outputs must be finite, and
	// not stuck at a rail once all inputs are 0 V (a NaN clamped to +12 V is finite, so the first test alone misses it)
	bool stuck = false, railed = false;
	// Round 0 with the default knobs (nothing muted), then random ones
	for (int round = 0; round < 5 && !stuck && !railed; ++round) {
		for (int i = 0; i < (int) module->params.size(); ++i)
			if (engine::ParamQuantity* const pq = module->paramQuantities[i]) {
				if (round == 0)
					pq->reset();
				else
					pq->setScaledValue(unit(rng));
			}
		// The cables of this round, and which outputs sit at a rail with them at 0 V before any NaN (a voice count of
		// 16 V, a clamped sum: by design, not stuck)
		randomize(false);
		std::vector<int> chans(nIn);
		for (int i = 0; i < nIn; ++i) {
			chans[i] = module->inputs[i].channels;
			for (int c = 0; c < engine::PORT_MAX_CHANNELS; ++c)
				module->inputs[i].voltages[c] = 0.f;
		}
		std::vector<bool> railBefore(nOut * engine::PORT_MAX_CHANNELS, true);
		for (int n = 0; n < (int) fs / 2; ++n) {
			module->process(args);
			if (n > (int) fs / 4)
				for (int o = 0; o < nOut; ++o)
					for (int c = 0; c < module->outputs[o].getChannels(); ++c)
						if (std::fabs(module->outputs[o].getVoltage(c)) < 11.9f)
							railBefore[o * engine::PORT_MAX_CHANNELS + c] = false;
		}
		for (int n = 0; n < 480; ++n) {
			randomize(true);
			module->process(args);
		}
		// The same cables again, finite voltages
		for (int i = 0; i < nIn; ++i) {
			module->inputs[i].channels = chans[i];
			for (int c = 0; c < engine::PORT_MAX_CHANNELS; ++c)
				module->inputs[i].voltages[c] = c < chans[i] ? volts(rng) : 0.f;
		}
		for (int n = 0; n < (int) fs; ++n) {
			module->process(args);
			if (n > (int) fs / 2)
				for (int o = 0; o < nOut; ++o)
					for (int c = 0; c < module->outputs[o].getChannels(); ++c)
						stuck = stuck || !std::isfinite(module->outputs[o].getVoltage(c));
		}
		// Then all inputs at 0 V for a second: an output that still sits at a rail the whole time is stuck there
		for (int i = 0; i < nIn; ++i)
			for (int c = 0; c < engine::PORT_MAX_CHANNELS; ++c)
				module->inputs[i].voltages[c] = 0.f;
		std::vector<bool> atRail(nOut * engine::PORT_MAX_CHANNELS, true);
		for (int n = 0; n < (int) fs; ++n) {
			module->process(args);
			if (n > (int) fs / 2)
				for (int o = 0; o < nOut; ++o)
					for (int c = 0; c < module->outputs[o].getChannels(); ++c)
						if (std::fabs(module->outputs[o].getVoltage(c)) < 11.9f)
							atRail[o * engine::PORT_MAX_CHANNELS + c] = false;
		}
		for (int o = 0; o < nOut; ++o)
			for (int c = 0; c < module->outputs[o].getChannels(); ++c)
				railed = railed || (atRail[o * engine::PORT_MAX_CHANNELS + c] && !railBefore[o * engine::PORT_MAX_CHANNELS + c]);
	}
	if (railed)
		report("a NaN at the inputs leaves an output stuck at a rail (±12 V), still there with all inputs at 0 V");
	if (stuck)
		report("a NaN at the inputs stays in the module (outputs still NaN a second later)");
	return problems;
}


/** PATCHCORE_DEV_CHECK_SOUND=1: a clean sine into each input in turn (default knobs), and nothing at all; every output that
sounds gets a line: level, harmonics, everything that is neither (aliases, noise, beating) and the DC offset, in dB of the tone */
void soundOf(plugin::Model* model) {
	const int N = 1 << 16;
	const float fs = 48000.f;
	std::vector<double> re(N), im(N);
	auto spectrum = [&](const std::vector<float>& x) {
		for (int n = 0; n < N; ++n) {
			const double p = 2.0 * M_PI * n / N;
			re[n] = x[n] * (0.35875 - 0.48829 * std::cos(p) + 0.14128 * std::cos(2 * p) - 0.01168 * std::cos(3 * p));
			im[n] = 0.0;
		}
		for (int i = 1, j = 0; i < N; ++i) {
			int b = N >> 1;
			for (; j & b; b >>= 1)
				j ^= b;
			j ^= b;
			if (i < j)
				std::swap(re[i], re[j]);
		}
		for (int len = 2; len <= N; len <<= 1)
			for (int k = 0; k < len / 2; ++k) {
				const double wr = std::cos(-2 * M_PI * k / len), wi = std::sin(-2 * M_PI * k / len);
				for (int i = k; i < N; i += len) {
					const int q = i + len / 2;
					const double vr = re[q] * wr - im[q] * wi, vi = re[q] * wi + im[q] * wr;
					re[q] = re[i] - vr;
					im[q] = im[i] - vi;
					re[i] += vr;
					im[i] += vi;
				}
			}
	};
	const int inputs = (int) model->createModule()->inputs.size();
	for (int in = -1; in < inputs; ++in)
		for (const int bin : {1361, 6827}) {  // 996.8 Hz and 5000.2 Hz: whole periods, no window leakage into the harmonics
			if (in < 0 && bin != 1361)
				continue;
			engine::Module* const m = model->createModule();
			engine::Module::SampleRateChangeEvent src;
			src.sampleRate = fs;
			src.sampleTime = 1.f / fs;
			m->onSampleRateChange(src);
			engine::Module::ProcessArgs args;
			args.sampleRate = fs;
			args.sampleTime = 1.f / fs;
			for (engine::Output& o : m->outputs)
				o.channels = 1;
			if (in >= 0)
				m->inputs[in].channels = 1;
			std::vector<std::vector<float>> rec(m->outputs.size(), std::vector<float>(N));
			for (int n = -48000; n < N; ++n) {
				args.frame = n + 48000;
				if (in >= 0)
					m->inputs[in].voltages[0] = (float) (5.0 * std::sin(2 * M_PI * bin * ((n + 2 * N) % N) / (double) N));
				m->process(args);
				if (n >= 0)
					for (size_t o = 0; o < rec.size(); ++o)
						rec[o][n] = m->outputs[o].voltages[0];
			}
			for (size_t o = 0; o < rec.size(); ++o) {
				spectrum(rec[o]);
				double tone = 0, harm = 0, rest = 0, dc = 0;
				for (float v : rec[o])
					dc += v / N;
				for (int k = 5; k < N / 2; ++k) {
					const double e = re[k] * re[k] + im[k] * im[k];
					const int h = (k + bin / 2) / bin;
					if (h >= 1 && std::abs(k - h * bin) <= 4)
						(h == 1 ? tone : harm) += e;
					else
						rest += e;
				}
				const double full = 5.0 * N / 2 * 0.35875 * 5.0 * N / 2 * 0.35875 * 2.0;  // a 5 V sine, all its bins
				auto db = [](double x) { return 10.0 * std::log10(x + 1e-20); };
				if (tone + harm + rest < full * 1e-12 && std::fabs(dc) < 1e-3)
					continue;
				INFO("SOUND %-11s %-14s %5s -> %-14s level %7.1f  harm %7.1f  rest %7.1f  dc %+.3f V", model->slug.c_str(),
				     in < 0 ? "(nothing)" : m->inputInfos[in]->name.c_str(), in < 0 ? "" : bin == 1361 ? "1k" : "5k",
				     m->outputInfos[o]->name.c_str(), db(tone / full), db(harm / std::max(tone, full * 1e-9)), db(rest / std::max(tone, full * 1e-9)), dc);
			}
			delete m;
		}
}


int checkModel(plugin::Model* model) {
	int problems = 0;
	auto report = [&](const std::string& msg) {
		WARN("DEV CHECK %s: %s", model->slug.c_str(), msg.c_str());
		++problems;
	};
	engine::Module* const module = model->createModule();
	app::ModuleWidget* const mw = model->createModuleWidget(module);
	const math::Rect panel(math::Vec(), mw->box.size);

	// Every param and port has a widget, a name and a description
	for (int i = 0; i < (int) module->params.size(); ++i) {
		engine::ParamQuantity* const pq = module->paramQuantities[i];
		// The consoles keep most controls in the Mixer view, not on the panel; a param "kept for old patches" has
		// left the panel on purpose
		const bool kept = pq && pq->description.compare(0, 21, "Kept for old patches:") == 0;
		if (mw->getParam(i) == nullptr && model->slug.compare(0, 7, "Console") != 0 && !kept)
			report(string::f("param %d (%s) has no widget", i, pq ? pq->name.c_str() : "?"));
		if (pq == nullptr || pq->name.empty())
			report(string::f("param %d has no name", i));
	}
	for (int out = 0; out < 2; ++out) {
		const int n = (int) (out ? module->outputs.size() : module->inputs.size());
		for (int i = 0; i < n; ++i) {
			engine::PortInfo* const info = out ? module->outputInfos[i] : module->inputInfos[i];
			const char* const kind = out ? "output" : "input";
			if ((out ? mw->getOutput(i) : mw->getInput(i)) == nullptr)
				report(string::f("%s %d (%s) has no widget", kind, i, info ? info->name.c_str() : "?"));
			if (info == nullptr || info->name.empty())
				report(string::f("%s %d has no name", kind, i));
			else if (info->description.empty())
				report(string::f("%s %d (%s) has no description (tooltip)", kind, i, info->name.c_str()));
		}
	}

	// Widgets for ids that exist; then overlaps and the panel edge, per side
	std::vector<Item> front, back;
	for (app::ParamWidget* pw : mw->getParams()) {
		if (pw->paramId < 0 || pw->paramId >= (int) module->params.size()) {
			report(string::f("a param widget points at id %d", pw->paramId));
			continue;
		}
		front.push_back({"param " + module->paramQuantities[pw->paramId]->name, pw->box});
	}
	for (int out = 0; out < 2; ++out) {
		for (app::PortWidget* p : out ? mw->getOutputs() : mw->getInputs()) {
			const int n = (int) (out ? module->outputs.size() : module->inputs.size());
			if (p->portId < 0 || p->portId >= n) {
				report(string::f("a port widget points at id %d", p->portId));
				continue;
			}
			engine::PortInfo* const info = out ? module->outputInfos[p->portId] : module->inputInfos[p->portId];
			const std::string what = std::string(out ? "output " : "input ") + (info ? info->name : "?");
			(portSide(p) == SIDE_BACK ? back : front).push_back({what, p->box});
		}
	}
	for (std::vector<Item>* side : {&front, &back}) {
		const char* const sideName = side == &front ? "front" : "back";
		for (size_t a = 0; a < side->size(); ++a) {
			const Item& ia = (*side)[a];
			if (!panel.contains(ia.box.pos) || !panel.contains(ia.box.getBottomRight().minus(math::Vec(1.f, 1.f))))
				report(string::f("%s: %s sticks out of the panel", sideName, ia.what.c_str()));
			for (size_t b = a + 1; b < side->size(); ++b) {
				// A Patchbay's "smart jack": the input and the output of a channel share one place on purpose
				const std::string& wa = ia.what;
				const std::string& wb = (*side)[b].what;
				const bool pair = wa.compare(0, 6, "input ") == 0 && wb.compare(0, 7, "output ") == 0 && wa.substr(6) == wb.substr(7);
				if (!pair && overlaps(ia.box, (*side)[b].box))
					report(string::f("%s: %s overlaps %s", sideName, ia.what.c_str(), (*side)[b].what.c_str()));
			}
		}
	}
	problems += roundTrip(model, module);
	const char* const seedEnv = std::getenv("PATCHCORE_DEV_CHECK_SEED");
	const char* const rateEnv = std::getenv("PATCHCORE_DEV_CHECK_RATE");
	const unsigned seed = seedEnv ? (unsigned) std::atoi(seedEnv) : 1234u;
	const float fs = rateEnv ? std::max(8000.f, (float) std::atof(rateEnv)) : 48000.f;
	problems += fuzz(model, module, seed, fs);
	problems += damagedData(model, module, seed, fs);
	// The module and its widget are left to the closing app (they were never added to the engine or the rack)
	INFO("DEV CHECK %s: %d problem(s)", model->slug.c_str(), problems);
	return problems;
}

} // namespace


void devCheck() {
	plugin::Plugin* const p = plugin::getPlugin("JXMP");
	if (p == nullptr) {
		WARN("DEV CHECK: no JXMP plugin");
		return;
	}
	if (std::getenv("PATCHCORE_DEV_CHECK_SOUND")) {
		const char* const one = std::getenv("PATCHCORE_DEV_CHECK_ONLY");
		for (plugin::Model* model : p->models)
			if (!one || model->slug == one)
				soundOf(model);
		INFO("DEV CHECK DONE: measured");
		APP->window->close();
		return;
	}
	int total = checkPatches();
	const char* const only = std::getenv("PATCHCORE_DEV_CHECK_ONLY");
	// _LIVES=<n>: only makes and deletes modules, n rounds of eight, each told the sample rate at once (as the engine does)
	if (const char* const lives = std::getenv("PATCHCORE_DEV_CHECK_LIVES")) {
		for (int round = 0; round < std::atoi(lives); ++round)
			for (plugin::Model* model : p->models) {
				if (only && model->slug != only)
					continue;
				engine::Module* m[8];
				for (engine::Module*& x : m) {
					x = model->createModule();
					engine::Module::SampleRateChangeEvent src;
					src.sampleRate = APP->engine->getSampleRate();
					src.sampleTime = 1.f / src.sampleRate;
					x->onSampleRateChange(src);
					// With _PLAY also plays at once
					engine::Module::ProcessArgs args;
					args.sampleRate = src.sampleRate;
					args.sampleTime = src.sampleTime;
					for (args.frame = 0; std::getenv("PATCHCORE_DEV_CHECK_PLAY") && args.frame < 2000; ++args.frame)
						x->process(args);
				}
				for (engine::Module* x : m)
					delete x;
			}
		INFO("DEV CHECK DONE: lived");
		APP->window->close();
		return;
	}
	for (plugin::Model* model : p->models)
		if (!only || model->slug == only)
			total += checkModel(model);
	if (!std::getenv("PATCHCORE_DEV_CHECK_SEED"))
		for (plugin::Model* model : p->models)
			loadOf(model);
	INFO("DEV CHECK DONE: %d model(s), %d problem(s)", (int) p->models.size(), total);
	APP->window->close();
}

} // namespace patchcore
} // namespace rack
