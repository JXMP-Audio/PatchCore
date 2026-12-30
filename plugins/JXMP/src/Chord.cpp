/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-CHORD: one note in, a chord of the chosen key out, with its name and its keys in the window. Inversions that lead
 * smoothly from chord to chord, open voicings and a strum.
 */

#include "JXMPWidget.hpp"
#include "dsp/Chord.hpp"

#include <atomic>

namespace {

namespace ch = jxmp::chord;
const NVGcolor kRose = nvgRGB(0xff, 0x6b, 0x8b);

struct ChordModule : engine::Module {
	enum ParamIds { SCALE_PARAM, ROOT_PARAM, OCTAVE_PARAM, TYPE_PARAM, INVERSION_PARAM, SPREAD_PARAM, STRUM_PARAM, TEST_PARAM, NUM_PARAMS };
	enum InputIds { VOCT_INPUT, GATE_INPUT, ROOT_INPUT, TYPE_INPUT, NUM_INPUTS };
	enum OutputIds { VOCT_OUTPUT, GATE_OUTPUT, BASS_OUTPUT, NUM_OUTPUTS };
	enum LightIds { TEST_LIGHT, NUM_LIGHTS };

	/** For the window */
	std::atomic<int> shown[ch::kMost], count{0}, base{0}, degree{1}, key{0}, root{0}, type{0};
	std::atomic<bool> on{false};

	ChordModule() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configSwitch(SCALE_PARAM, 0.f, ch::NUM_KEYS - 1, 0.f, "Scale", std::vector<std::string>(ch::kKeyNames, ch::kKeyNames + ch::NUM_KEYS))
		    ->description = "Every chord is made of notes of this scale. ALL MAJOR and ALL MINOR give every note the same kind of chord instead.";
		configSwitch(ROOT_PARAM, 0.f, 11.f, 0.f, "Root", std::vector<std::string>(ch::kNoteNames, ch::kNoteNames + 12))->description = "The note the scale starts on.";
		configParam(OCTAVE_PARAM, -2.f, 2.f, 0.f, "Octave")->description = "Moves the whole chord by octaves.";
		paramQuantities[OCTAVE_PARAM]->snapEnabled = true;
		configSwitch(TYPE_PARAM, 0.f, ch::NUM_TYPES - 1, 0.f, "Chord", std::vector<std::string>(ch::kTypeNames, ch::kTypeNames + ch::NUM_TYPES))
		    ->description = "How many notes and which. Major or minor follows from the scale.";
		configSwitch(INVERSION_PARAM, 0.f, 4.f, 0.f, "Inversion", {"Root position", "First", "Second", "Third", "Smooth"})
		    ->description = "Which note is the lowest. SMOOTH picks the one closest to the chord before, like a pianist does.";
		configSwitch(SPREAD_PARAM, 0.f, 2.f, 0.f, "Spread", {"Close", "Open", "Wide"})->description = "How far apart the notes lie.";
		configParam(STRUM_PARAM, -0.08f, 0.08f, 0.f, "Strum", " ms", 0.f, 1000.f)->description = "Time from note to note: right from the lowest up, left from the highest down.";
		configButton(TEST_PARAM, "Test")->description = "Plays the chord.";
		configInput(VOCT_INPUT, "V/Oct")->description = "The note the chord stands on, 1 V per octave. Moved to the nearest note of the scale.";
		configInput(GATE_INPUT, "Gate")->description = "Plays the chord. Empty = it always sounds, with a new start at every change.";
		configInput(ROOT_INPUT, "Root")->description = "Adds to ROOT, 1 V per octave: changes the key.";
		configInput(TYPE_INPUT, "Chord")->description = "Adds to CHORD, 1 V per position.";
		configOutput(VOCT_OUTPUT, "V/Oct")->description = "The notes, polyphonic (3 to 5), the lowest first.";
		configOutput(GATE_OUTPUT, "Gate")->description = "A gate for every note, polyphonic.";
		configOutput(BASS_OUTPUT, "Bass")->description = "The note the chord stands on, one octave down, for a bass.";
		configBypass(VOCT_INPUT, VOCT_OUTPUT);
		configBypass(GATE_INPUT, GATE_OUTPUT);
		for (std::atomic<int>& s : shown)
			s = 0;
		slow.setDivision(64);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override { player.setRate(e.sampleRate); }

	int choice(int param) { return (int) std::round(params[param].getValue()); }

	void process(const ProcessArgs& args) override {
		// A chord stands still for thousands of samples: made again only when something moves
		if (slow.process() || first) {
			settings.key = choice(SCALE_PARAM);
			settings.inversion = choice(INVERSION_PARAM);
			settings.spread = choice(SPREAD_PARAM);
			strum = params[STRUM_PARAM].getValue();
			if (std::fabs(strum) < 0.001f)
				strum = 0.f;
			octave = choice(OCTAVE_PARAM);
			rootKnob = choice(ROOT_PARAM);
			typeKnob = choice(TYPE_PARAM);
			lights[TEST_LIGHT].setBrightnessSmooth(params[TEST_PARAM].getValue(), args.sampleTime * 64);
			publish();
		}
		const float in = inputs[VOCT_INPUT].getVoltage() + octave, rootCv = inputs[ROOT_INPUT].getVoltage(), typeCv = inputs[TYPE_INPUT].getVoltage();
		settings.root = ch::wrap(rootKnob + (std::isfinite(rootCv) ? (int) std::lround(math::clamp(rootCv, -10.f, 10.f) * 12.f) : 0), 12);
		settings.type = math::clamp(typeKnob + (std::isfinite(typeCv) ? (int) std::lround(math::clamp(typeCv, -10.f, 10.f)) : 0), 0, ch::NUM_TYPES - 1);
		const int now[6] = {settings.key, settings.root, settings.type, settings.inversion, settings.spread, 0};
		if (first || in != lastIn || !std::equal(now, now + 6, last)) {
			first = false;
			lastIn = in;
			std::copy(now, now + 6, last);
			notes = voicer.build(settings, in);
		}
		const bool gated = inputs[GATE_INPUT].isConnected();
		const float g = inputs[GATE_INPUT].getVoltage() + params[TEST_PARAM].getValue() * 10.f;
		down = g >= 1.f || (down && g > 0.1f);
		player.process(notes, down, gated || !inputs[VOCT_INPUT].isConnected(), strum);

		outputs[VOCT_OUTPUT].setChannels(player.channels);
		outputs[GATE_OUTPUT].setChannels(player.channels);
		for (int i = 0; i < player.channels; ++i) {
			outputs[VOCT_OUTPUT].setVoltage(player.volts[i], i);
			outputs[GATE_OUTPUT].setVoltage(player.gate(i) ? 10.f : 0.f, i);
		}
		// Like the notes, the bass stays where it is once the key is up
		if (player.gate(0) || player.gate(player.channels - 1))
			bass = notes.base / 12.f - 1.f;
		outputs[BASS_OUTPUT].setVoltage(bass);
	}

private:
	ch::Voicer voicer;
	ch::Player player;
	ch::Settings settings;
	ch::Notes notes;
	dsp::ClockDivider slow;
	float strum = 0.f, lastIn = 0.f, bass = -1.f;
	int octave = 0, rootKnob = 0, typeKnob = 0, last[6] = {};
	bool first = true, down = false;

	void publish() {
		for (int i = 0; i < ch::kMost; ++i)
			shown[i] = notes.semi[i];
		count = notes.count;
		base = notes.base;
		degree = notes.degree;
		key = settings.key;
		root = settings.root;
		type = settings.type;
		on = player.gate(0) || player.gate(player.channels - 1);
	}
};


/** The name of the chord, its place in the key, and three octaves of keys */
struct ChordWindow : widget::TransparentWidget {
	ChordModule* module = nullptr;

	void draw(const DrawArgs& args) override {
		jxmp::style::vfdWindow(args.vg, box.size, kRose);
		TransparentWidget::draw(args);
	}

	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1)
			drawLit(args.vg);
		TransparentWidget::drawLayer(args, layer);
	}

	void drawLit(NVGcontext* vg) {
		namespace st = jxmp::style;
		const float w = box.size.x, h = box.size.y, pad = st::vfdBezel(box.size), left = pad + 5.f, right = w - pad - 5.f;
		const NVGcolor lit = st::vfdTint(kRose);
		ch::Settings s;
		ch::Notes n;
		bool on = true;
		if (module) {
			s.key = module->key;
			s.root = module->root;
			s.type = module->type;
			n = ch::Voicer().build(s, module->base / 12.f);
			n.count = module->count;
			for (int i = 0; i < ch::kMost; ++i)
				n.semi[i] = module->shown[i];
			on = module->on;
			if (n.count && ch::wrap(n.semi[0] - n.base, 12))
				n.name += std::string("/") + ch::kNoteNames[ch::wrap(n.semi[0], 12)];
		}
		else {
			s.type = ch::SEVENTH;
			s.inversion = 1;
			n = ch::Voicer().build(s, -3 / 12.f);
		}
		nvgSave(vg);
		nvgScissor(vg, pad, pad, w - 2 * pad, h - 2 * pad);
		st::vfdText(vg, math::Vec(left, pad + 16.f), n.name, n.name.size() > 9 ? 13.f : 19.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, color::alpha(lit, on ? 1.f : 0.6f));
		const bool keyed = s.key < ch::ALL_MAJOR;
		st::vfdText(vg, math::Vec(right, pad + 8.f), string::uppercase((keyed ? std::string(ch::kNoteNames[s.root]) + " " : "") + ch::kKeyNames[s.key]), 7.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, color::alpha(lit, 0.8f));
		static const char* const roman[8] = {"", "I", "II", "III", "IV", "V", "VI", "VII"};
		if (keyed)
			st::vfdText(vg, math::Vec(right, pad + 20.f), roman[math::clamp(n.degree, 0, 7)], 11.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, color::alpha(lit, 0.8f));

		// Three octaves from the C under the lowest note
		const float top = pad + 31.f, bottom = h - pad - 4.f, white = (right - left) / 21.f;
		const int from = 12 * (int) std::floor(n.semi[0] / 12.f);
		static const int whites[7] = {0, 2, 4, 5, 7, 9, 11};
		auto plays = [&](int semi) { return std::find(n.semi, n.semi + n.count, semi) != n.semi + n.count; };
		auto pressed = [&](float x, float wide, float tall) {
			nvgBeginPath(vg);
			nvgRoundedRect(vg, x, top, wide, tall, 1.f);
			nvgFillColor(vg, color::alpha(lit, on ? 0.95f : 0.5f));
			nvgFill(vg);
			if (on) {
				nvgBeginPath(vg);
				nvgRect(vg, x - 6.f, top - 6.f, wide + 12.f, tall + 12.f);
				nvgFillPaint(vg, nvgBoxGradient(vg, x, top, wide, tall, 2.f, 8.f, color::alpha(lit, 0.3f), color::alpha(lit, 0.f)));
				nvgFill(vg);
			}
		};
		for (int i = 0; i < 21; ++i) {
			const float x = left + i * white;
			if (plays(from + 12 * (i / 7) + whites[i % 7]))
				pressed(x + 0.6f, white - 1.2f, bottom - top);
			nvgBeginPath(vg);
			nvgRoundedRect(vg, x + 0.6f, top, white - 1.2f, bottom - top, 1.f);
			nvgStrokeWidth(vg, 0.6f);
			nvgStrokeColor(vg, color::alpha(lit, 0.35f));
			nvgStroke(vg);
		}
		for (int i = 0; i < 21; ++i) {
			const int semi = whites[i % 7] + 1;
			if (i % 7 == 2 || i % 7 == 6)
				continue;
			const float x = left + (i + 1) * white - 0.3f * white, wide = 0.6f * white, tall = 0.58f * (bottom - top);
			nvgBeginPath(vg);
			nvgRoundedRect(vg, x - 0.7f, top - 0.5f, wide + 1.4f, tall + 1.2f, 1.f);
			nvgFillColor(vg, nvgRGB(0x14, 0x09, 0x0c));
			nvgFill(vg);
			if (plays(from + 12 * (i / 7) + semi))
				pressed(x, wide, tall);
			else {
				nvgBeginPath(vg);
				nvgRoundedRect(vg, x, top, wide, tall, 1.f);
				nvgFillColor(vg, color::alpha(lit, 0.16f));
				nvgFill(vg);
			}
		}
		nvgRestore(vg);
		st::vfdGlare(vg, box.size);
	}
};


struct ChordWidget : JXMPModuleWidget {
	ChordWidget(ChordModule* const module) {
		namespace st = jxmp::style;
		setup(module, "JX-CHORD", kRose, 14);
		styled();
		const float xs[3] = {14.f, 35.56f, 57.1f}, size = 7.5f;
		ChordWindow* const window = new ChordWindow;
		window->module = module;
		window->box = math::Rect(mm2px(math::Vec(5.5f, 18.5f)), mm2px(math::Vec(60.1f, 30.f)));
		addChild(window);

		auto even = [](int from, int to, const char* a, const char* b) {
			std::vector<st::Mark> marks;
			for (int i = from; i <= to; ++i)
				marks.push_back({(float) i, i == from ? a : i == to ? b : ""});
			return marks;
		};
		section(4.f, 51.5f, 63.1f, 22.f, "KEY");
		label(math::Vec(xs[0], 55.5f), "SCALE", size);
		knob(math::Vec(xs[0], 64.5f), ChordModule::SCALE_PARAM, 9.5f, st::CAP_MAIN, 0.f, ch::NUM_KEYS - 1, even(0, ch::NUM_KEYS - 1, "", ""));
		label(math::Vec(xs[1], 55.5f), "ROOT", size);
		knob(math::Vec(xs[1], 64.5f), ChordModule::ROOT_PARAM, 9.5f, st::CAP_WHITE, 0.f, 11.f, even(0, 11, "C", "B"));
		label(math::Vec(xs[2], 55.5f), "OCTAVE", size);
		knob(math::Vec(xs[2], 64.5f), ChordModule::OCTAVE_PARAM, 9.5f, st::CAP_GREY, -2.f, 2.f, even(-2, 2, "-2", "+2"));

		section(4.f, 75.5f, 63.1f, 22.f, "CHORD");
		label(math::Vec(xs[0], 79.5f), "CHORD", size);
		knob(math::Vec(xs[0], 88.5f), ChordModule::TYPE_PARAM, 9.5f, st::CAP_MAIN, 0.f, ch::NUM_TYPES - 1, even(0, ch::NUM_TYPES - 1, "", ""));
		label(math::Vec(xs[1], 79.5f), "INVERSION", size);
		knob(math::Vec(xs[1], 88.5f), ChordModule::INVERSION_PARAM, 9.5f, st::CAP_WHITE, 0.f, 4.f, even(0, 4, "ROOT", "SMOOTH"));
		label(math::Vec(xs[2], 79.5f), "SPREAD", size);
		knob(math::Vec(xs[2], 88.5f), ChordModule::SPREAD_PARAM, 9.5f, st::CAP_WHITE, 0.f, 2.f, even(0, 2, "CLOSE", "WIDE"));

		section(4.f, 99.5f, 63.1f, 18.5f, "PLAY");
		label(math::Vec(xs[0], 102.8f), "STRUM", size);
		knob(math::Vec(xs[0], 110.8f), ChordModule::STRUM_PARAM, 7.5f, st::CAP_GREY, -0.08f, 0.08f, {{-0.08f, "DOWN"}, {0.f, ""}, {0.08f, "UP"}});
		label(math::Vec(xs[2], 102.8f), "TEST", size);
		addParam(createLightParamCentered<VCVLightBezel<WhiteLight>>(mm2px(math::Vec(xs[2], 110.8f)), module, ChordModule::TEST_PARAM, ChordModule::TEST_LIGHT));

		// Back: sockets
		for (int i = 0; i < ChordModule::NUM_INPUTS; ++i)
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(18.f, 36.f + i * 20.f)), module, i));
		for (int i = 0; i < ChordModule::NUM_OUTPUTS; ++i)
			addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(53.f, 36.f + i * 20.f)), module, i));
	}
};

} // namespace

Model* modelJXMPChord = createModel<ChordModule, ChordWidget>("Chord");
