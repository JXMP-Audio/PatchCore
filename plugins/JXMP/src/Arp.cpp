/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-ARP: arpeggiator. Hold a chord and it plays the notes one after the other: eight orders, up to four octaves, ten
 * rhythms, on its own tempo, on the transport or on a clock. The window shows the steps and the notes to come.
 */

#include "JXMPWidget.hpp"
#include "dsp/Arp.hpp"
#include "plugincontext.hpp"

#include <atomic>

namespace {

namespace ar = jxmp::arp;
const NVGcolor kCoral = nvgRGB(0xff, 0x9a, 0x76);
const char* const kModes[ar::NUM_MODES] = {"Up", "Down", "Up / down", "Down / up", "In / out", "As played", "Random", "Chord"};
const char* const kRateNames[ar::kNumRates] = {"1/1", "1/2", "1/4", "1/4T", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
const char* const kNotes[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

struct ArpModule : engine::Module {
	enum ParamIds {
		MODE_PARAM, OCTAVES_PARAM, RHYTHM_PARAM, TEMPO_PARAM, RATE_PARAM, GATE_PARAM, SWING_PARAM, SYNC_PARAM, HOLD_PARAM, RESET_PARAM, NUM_PARAMS
	};
	enum InputIds { VOCT_INPUT, GATE_INPUT, VELOCITY_INPUT, CLOCK_INPUT, RESET_INPUT, HOLD_INPUT, NUM_INPUTS };
	enum OutputIds { VOCT_OUTPUT, GATE_OUTPUT, VELOCITY_OUTPUT, NUM_OUTPUTS };
	enum LightIds { HOLD_LIGHT, RESET_LIGHT, NUM_LIGHTS };

	CardinalPluginContext* const pcontext;
	/** For the window */
	std::atomic<int> count{0};
	std::atomic<float> held[16];
	std::atomic<long> step{0}, note{0};
	std::atomic<bool> sounds{false};

	ArpModule() : pcontext(static_cast<CardinalPluginContext*>(APP)) {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configSwitch(MODE_PARAM, 0.f, ar::NUM_MODES - 1, 0.f, "Mode", std::vector<std::string>(kModes, kModes + ar::NUM_MODES))
		    ->description = "The order of the notes. IN / OUT goes lowest, highest, second lowest…; CHORD plays them together.";
		configParam(OCTAVES_PARAM, 1.f, 4.f, 1.f, "Octaves")->description = "Repeats the chord this many octaves up.";
		paramQuantities[OCTAVES_PARAM]->snapEnabled = true;
		std::vector<std::string> rhythms;
		for (const ar::Rhythm& r : ar::kRhythms)
			rhythms.push_back(r.name);
		configSwitch(RHYTHM_PARAM, 0.f, ar::kNumRhythms - 1, 0.f, "Rhythm", rhythms)->description = "Which steps play and which are rests.";
		configParam(TEMPO_PARAM, 30.f, 300.f, 120.f, "Tempo", " BPM")->description = "Its own tempo, used with OWN and nothing in CLOCK.";
		configSwitch(RATE_PARAM, 0.f, ar::kNumRates - 1, 4.f, "Rate", std::vector<std::string>(kRateNames, kRateNames + ar::kNumRates))
		    ->description = "Length of one step (T = triplet). With a cable in CLOCK every pulse is one step.";
		configParam(GATE_PARAM, 0.05f, 1.f, 0.5f, "Gate", "%", 0.f, 100.f)->description = "Length of the notes: short on the left, tied together at 100 %.";
		configParam(SWING_PARAM, 0.5f, 0.75f, 0.5f, "Swing", "%", 0.f, 100.f)->description = "Delays every second step: 50 % straight, 66 % triplet feel. Not used with a cable in CLOCK.";
		configSwitch(SYNC_PARAM, 0.f, 1.f, 1.f, "Tempo from", {"Own", "Sync (transport)"})
		    ->description = "SYNC: the tempo of PatchCore or the DAW, on its beat while it plays. OWN: the TEMPO knob.";
		configSwitch(HOLD_PARAM, 0.f, 1.f, 0.f, "Hold", {"Off", "On"})->description = "Goes on when the keys are let go. The next chord replaces the old one.";
		configButton(RESET_PARAM, "Reset")->description = "Back to the first note.";
		configInput(VOCT_INPUT, "V/Oct")->description = "The held chord: pitch, 1 V per octave. Polyphonic.";
		configInput(GATE_INPUT, "Gate")->description = "Which keys are down. Polyphonic; empty = every channel of V/OCT is held all the time.";
		configInput(VELOCITY_INPUT, "Vel")->description = "Velocity of the keys, comes out with each note. Polyphonic.";
		configInput(CLOCK_INPUT, "Clock")->description = "Every pulse is one step, e.g. from x4 of JX-CLK. TEMPO, RATE and SWING are not used then.";
		configInput(RESET_INPUT, "Reset")->description = "A trigger sends it back to the first note.";
		configInput(HOLD_INPUT, "Hold")->description = "A gate holds like the HOLD button.";
		configOutput(VOCT_OUTPUT, "V/Oct")->description = "Pitch of the note, 1 V per octave. Polyphonic only in the CHORD mode.";
		configOutput(GATE_OUTPUT, "Gate")->description = "10 V while the note sounds.";
		configOutput(VELOCITY_OUTPUT, "Vel")->description = "Velocity of the note (8 V with nothing in VEL).";
		configBypass(VOCT_INPUT, VOCT_OUTPUT);
		configBypass(GATE_INPUT, GATE_OUTPUT);
		configBypass(VELOCITY_INPUT, VELOCITY_OUTPUT);
		for (std::atomic<float>& h : held)
			h = 0.f;
		slow.setDivision(64);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override { core.setRate(e.sampleRate); }

	int choice(int param, int most) { return math::clamp((int) std::round(params[param].getValue()), 0, most); }

	void process(const ProcessArgs& args) override {
		if (slow.process()) {
			settings.mode = choice(MODE_PARAM, ar::NUM_MODES - 1);
			settings.octaves = choice(OCTAVES_PARAM, 4);
			settings.rhythm = choice(RHYTHM_PARAM, ar::kNumRhythms - 1);
			settings.rate = choice(RATE_PARAM, ar::kNumRates - 1);
			settings.gate = params[GATE_PARAM].getValue();
			settings.swing = params[SWING_PARAM].getValue();
			sync = params[SYNC_PARAM].getValue() > 0.5f && pcontext && pcontext->bbtValid && pcontext->beatsPerMinute > 0.0;
			settings.bpm = sync ? (float) pcontext->beatsPerMinute : params[TEMPO_PARAM].getValue();
			settings.hold = params[HOLD_PARAM].getValue() > 0.5f || inputs[HOLD_INPUT].getVoltage() >= 1.f;
			const int n = core.count();
			for (int i = 0; i < n; ++i)
				held[i] = core.sorted(i);
			count = n;
			step = core.step();
			note = core.note();
			sounds = core.gate();
			lights[HOLD_LIGHT].setBrightness(settings.hold);
			lights[RESET_LIGHT].setBrightnessSmooth(params[RESET_PARAM].getValue(), args.sampleTime * 64);
		}

		const bool keys = inputs[GATE_INPUT].isConnected();
		const int channels = inputs[VOCT_INPUT].isConnected() || keys ? std::max(1, keys ? inputs[GATE_INPUT].getChannels() : inputs[VOCT_INPUT].getChannels()) : 0;
		unsigned gates = 0;
		float volts[16] = {}, velocity[16];
		for (int c = 0; c < channels; ++c) {
			volts[c] = inputs[VOCT_INPUT].getPolyVoltage(c);
			velocity[c] = inputs[VELOCITY_INPUT].isConnected() ? inputs[VELOCITY_INPUT].getPolyVoltage(c) : 8.f;
			// Schmitt: on at 1 V, off at 0.1 V
			const float g = keys ? inputs[GATE_INPUT].getVoltage(c) : 10.f;
			if (g >= 1.f || (g > 0.1f && (down >> c) & 1))
				gates |= 1u << c;
		}
		down = gates;

		ar::Time time;
		time.clocked = inputs[CLOCK_INPUT].isConnected();
		time.pulse = clock.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 1.f) && time.clocked;
		time.reset = reset.process(inputs[RESET_INPUT].getVoltage() + params[RESET_PARAM].getValue() * 10.f, 0.1f, 1.f);
		time.playing = sync && pcontext->playing;
		if (time.playing) {
			// The transport says where it is once per audio block; in between it moves on by itself
			if (!wasPlaying || pcontext->processCounter != block) {
				block = pcontext->processCounter;
				const double tick = pcontext->ticksPerBeat > 0.0 ? pcontext->tick / pcontext->ticksPerBeat : 0.0;
				beats = (double) (pcontext->bar - 1) * pcontext->beatsPerBar + (pcontext->beat - 1) + tick;
			}
			else
				beats += args.sampleTime * pcontext->beatsPerMinute / 60.0;
			time.beats = beats;
		}
		wasPlaying = time.playing;
		core.process(settings, time, volts, velocity, gates, channels);

		outputs[VOCT_OUTPUT].setChannels(core.channels);
		outputs[GATE_OUTPUT].setChannels(core.channels);
		outputs[VELOCITY_OUTPUT].setChannels(core.channels);
		const float gate = core.gate() ? 10.f : 0.f;
		for (int c = 0; c < core.channels; ++c) {
			outputs[VOCT_OUTPUT].setVoltage(core.volts[c], c);
			outputs[GATE_OUTPUT].setVoltage(gate, c);
			outputs[VELOCITY_OUTPUT].setVoltage(core.velocity[c], c);
		}
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		core = ar::Arp();
		core.setRate(APP->engine->getSampleRate());
	}

private:
	ar::Arp core;
	ar::Settings settings;
	dsp::SchmittTrigger clock, reset;
	dsp::ClockDivider slow;
	unsigned down = 0;
	uint32_t block = 0;
	double beats = 0.0;
	bool sync = false, wasPlaying = false;
};


/** Sixteen steps: the notes as bars at their height, the one that plays is bright, rests are empty */
struct ArpWindow : widget::TransparentWidget {
	ArpModule* module = nullptr;

	void draw(const DrawArgs& args) override {
		jxmp::style::vfdWindow(args.vg, box.size, kCoral);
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
		const NVGcolor lit = st::vfdTint(kCoral);
		int size = 4, mode = ar::UP, octaves = 2, rhythm = 1, rate = 6;
		long step = 5, note = 4;
		float held[16] = {0.f, 4 / 12.f, 7 / 12.f, 11 / 12.f};
		bool sounds = true;
		if (module) {
			size = module->count;
			mode = module->choice(ArpModule::MODE_PARAM, ar::NUM_MODES - 1);
			octaves = std::max(1, module->choice(ArpModule::OCTAVES_PARAM, 4));
			rhythm = module->choice(ArpModule::RHYTHM_PARAM, ar::kNumRhythms - 1);
			rate = module->choice(ArpModule::RATE_PARAM, ar::kNumRates - 1);
			step = module->step;
			note = module->note;
			sounds = module->sounds;
			for (int i = 0; i < size; ++i)
				held[i] = module->held[i];
		}
		nvgSave(vg);
		nvgScissor(vg, pad, pad, w - 2 * pad, h - 2 * pad);
		st::vfdText(vg, math::Vec(left, pad + 7.f), string::uppercase(kModes[mode]), 8.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, lit);
		const bool clocked = module && module->inputs[ArpModule::CLOCK_INPUT].isConnected();
		st::vfdText(vg, math::Vec(right, pad + 7.f), string::uppercase(ar::kRhythms[rhythm].name) + "  " + (clocked ? "CLOCK" : kRateNames[rate]), 8.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, lit);

		// The steps of the bar
		const ar::Rhythm& r = ar::kRhythms[rhythm];
		const float top = pad + 17.f, bottom = h - pad - 19.f, cell = (right - left) / 16.f;
		const int now = (int) (((step % 16) + 16) % 16);
		const long first = step - now;
		auto plays = [&](long s) { return r.steps[((s % r.length) + r.length) % r.length] == 'x'; };
		for (int i = 0; i < 16; ++i) {
			const bool hit = plays(first + i);
			nvgBeginPath(vg);
			nvgRoundedRect(vg, left + i * cell + 1.f, h - pad - 15.f, cell - 2.f, 2.2f, 1.f);
			nvgFillColor(vg, color::alpha(lit, i == now && size ? 1.f : hit ? 0.5f : 0.12f));
			nvgFill(vg);
		}
		if (size) {
			const float low = held[0], high = held[size - 1] + octaves - 1, range = std::max(high - low, 0.34f), middle = 0.5f * (low + high);
			auto bar = [&](int column, float volts, float bright) {
				const float y = (top + bottom) / 2 - (volts - middle) / range * (bottom - top - 4.f);
				nvgBeginPath(vg);
				nvgRoundedRect(vg, left + column * cell + 1.f, y - 1.7f, cell - 2.f, 3.4f, 1.2f);
				nvgFillColor(vg, color::alpha(lit, bright));
				nvgFill(vg);
				if (bright > 0.9f) {
					nvgBeginPath(vg);
					nvgRect(vg, left + column * cell - 5.f, y - 8.f, cell + 10.f, 16.f);
					nvgFillPaint(vg, nvgBoxGradient(vg, left + column * cell + 1.f, y - 1.7f, cell - 2.f, 3.4f, 2.f, 8.f, color::alpha(lit, 0.4f), color::alpha(lit, 0.f)));
					nvgFill(vg);
				}
			};
			const int total = size * octaves;
			// The number of the note at the start of this bar: count the hits back from the one that is on
			long number = note;
			for (int i = 0; i < now; ++i)
				number -= plays(first + i);
			for (int i = 0; i < 16; ++i) {
				if (!plays(first + i))
					continue;
				const bool on = i == now && sounds;
				const float dim = i < now ? 0.3f : 0.55f;
				const long k = number++;
				if (k < 0)
					continue;
				if (mode == ar::CHORD)
					for (int n = 0; n < size; ++n)
						bar(i, held[n] + k % octaves, on ? 1.f : dim);
				else if (mode == ar::RANDOM || mode == ar::PLAYED) {
					// Not known here: every note it may be, and the one that sounds
					for (int n = 0; n < total; ++n)
						bar(i, held[n % size] + n / size, 0.14f);
					if (on && module)
						bar(i, module->outputs[ArpModule::VOCT_OUTPUT].getVoltage(), 1.f);
				}
				else {
					const int n = ar::orderOf(mode, total, k);
					bar(i, held[n % size] + n / size, on ? 1.f : dim);
				}
			}
			std::string names;
			for (int i = 0; i < size && i < 9; ++i)
				names += std::string(i ? "  " : "") + kNotes[(((int) std::lround(held[i] * 12.f) % 12) + 12) % 12];
			st::vfdText(vg, math::Vec(w / 2, h - pad - 6.f), names, 8.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, lit);
		}
		else
			st::vfdText(vg, math::Vec(w / 2, (top + bottom) / 2), "HOLD A CHORD", 9.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, color::alpha(lit, 0.7f));
		nvgRestore(vg);
		st::vfdGlare(vg, box.size);
	}
};


struct ArpWidget : JXMPModuleWidget {
	ArpWidget(ArpModule* const module) {
		namespace st = jxmp::style;
		setup(module, "JX-ARP", kCoral, 18);
		styled();
		const float xs[4] = {14.f, 35.2f, 56.4f, 77.6f}, size = 7.5f;
		ArpWindow* const window = new ArpWindow;
		window->module = module;
		window->box = math::Rect(mm2px(math::Vec(5.5f, 18.5f)), mm2px(math::Vec(80.4f, 32.f)));
		addChild(window);

		auto even = [](int from, int to, const char* a, const char* b) {
			std::vector<st::Mark> marks;
			for (int i = from; i <= to; ++i)
				marks.push_back({(float) i, i == from ? a : i == to ? b : ""});
			return marks;
		};
		const float third[3] = {17.f, 45.72f, 74.4f};
		section(4.f, 53.f, 83.4f, 22.5f, "NOTES");
		label(math::Vec(third[0], 57.f), "MODE", size);
		knob(math::Vec(third[0], 66.f), ArpModule::MODE_PARAM, 10.f, st::CAP_MAIN, 0.f, ar::NUM_MODES - 1, even(0, ar::NUM_MODES - 1, "UP", "CHORD"));
		label(math::Vec(third[1], 57.f), "OCTAVES", size);
		knob(math::Vec(third[1], 66.f), ArpModule::OCTAVES_PARAM, 10.f, st::CAP_WHITE, 1.f, 4.f, even(1, 4, "1", "4"));
		label(math::Vec(third[2], 57.f), "RHYTHM", size);
		knob(math::Vec(third[2], 66.f), ArpModule::RHYTHM_PARAM, 10.f, st::CAP_MAIN, 0.f, ar::kNumRhythms - 1, even(0, ar::kNumRhythms - 1, "", ""));

		section(4.f, 77.5f, 83.4f, 22.f, "TIME");
		const char* const names[4] = {"TEMPO", "RATE", "GATE", "SWING"};
		for (int k = 0; k < 4; ++k)
			label(math::Vec(xs[k], 81.5f), names[k], size);
		knob(math::Vec(xs[0], 90.f), ArpModule::TEMPO_PARAM, 8.5f, st::CAP_WHITE, 30.f, 300.f, {{30.f, "30"}, {120.f, ""}, {210.f, ""}, {300.f, "300"}});
		knob(math::Vec(xs[1], 90.f), ArpModule::RATE_PARAM, 8.5f, st::CAP_MAIN, 0.f, ar::kNumRates - 1, even(0, ar::kNumRates - 1, "1/1", "1/32"));
		knob(math::Vec(xs[2], 90.f), ArpModule::GATE_PARAM, 8.5f, st::CAP_WHITE, 0.05f, 1.f, {{0.05f, "5"}, {0.5f, ""}, {1.f, "TIE"}});
		knob(math::Vec(xs[3], 90.f), ArpModule::SWING_PARAM, 8.5f, st::CAP_GREY, 0.5f, 0.75f, {{0.5f, "50"}, {0.66f, ""}, {0.75f, "75"}});

		section(4.f, 101.5f, 83.4f, 16.5f, "PLAY");
		toggle(math::Vec(xs[0], 110.5f), ArpModule::SYNC_PARAM, 2, {});
		ledLegends(math::Vec(xs[0], 110.5f), 2, {"SYNC", "OWN"});
		label(math::Vec(third[1], 104.5f), "HOLD", size);
		addParam(createLightParamCentered<VCVLightBezelLatch<WhiteLight>>(mm2px(math::Vec(third[1], 111.5f)), module, ArpModule::HOLD_PARAM, ArpModule::HOLD_LIGHT));
		label(math::Vec(third[2], 104.5f), "RESET", size);
		addParam(createLightParamCentered<VCVLightBezel<WhiteLight>>(mm2px(math::Vec(third[2], 111.5f)), module, ArpModule::RESET_PARAM, ArpModule::RESET_LIGHT));

		// Back: sockets
		for (int i = 0; i < 3; ++i) {
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(16.f, 38.f + i * 22.f)), module, ArpModule::VOCT_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(45.72f, 38.f + i * 22.f)), module, ArpModule::CLOCK_INPUT + i));
			addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(75.4f, 38.f + i * 22.f)), module, ArpModule::VOCT_OUTPUT + i));
		}
	}
};

} // namespace

Model* modelJXMPArpeggiator = createModel<ArpModule, ArpWidget>("Arpeggiator");
