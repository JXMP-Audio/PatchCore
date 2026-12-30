/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-STR: a plucked string without an oscillator. A gate plucks it, V/OCT tunes it; AUDIO IN makes any other sound
 * ring in the string instead. Polyphonic.
 */

#include "JXMPWidget.hpp"
#include "dsp/String.hpp"

#include <atomic>

namespace {

struct Str : engine::Module {
	enum ParamIds { DECAY_PARAM, BRIGHT_PARAM, DAMP_PARAM, POSITION_PARAM, HARD_PARAM, VELOCITY_PARAM, BOX_PARAM, TUNE_PARAM, TEST_PARAM, NUM_PARAMS };
	enum InputIds { PITCH_INPUT, GATE_INPUT, VELOCITY_INPUT, AUDIO_INPUT, DECAY_INPUT, BRIGHT_INPUT, POSITION_INPUT, DAMP_INPUT, NUM_INPUTS };
	enum OutputIds { OUT_OUTPUT, NUM_OUTPUTS };
	enum LightIds { TEST_LIGHT, NUM_LIGHTS };

	jxmp::StringVoice strings[16];
	jxmp::StringBody boxes[16];
	dsp::SchmittTrigger gates[16];
	dsp::BooleanTrigger test;
	/** For the window: the last plucked string, its pitch (V), where it is plucked and how far it swings (0..1) */
	int shown = 0;
	float swing = 0.f, flash = 0.f;
	std::atomic<float> showPitch{0.f}, showPosition{0.2f}, showSwing{0.f};

	static float seconds(float knob, float shortest, float ratio) {
		return shortest * std::pow(ratio, math::clamp(knob, 0.f, 1.f));
	}

	Str() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(DECAY_PARAM, 0.f, 1.f, 0.68f, "Decay", " s", 300.f, 0.1f)->description = "How long the string rings while the key is held, 0.1 to 30 s.";
		configParam(BRIGHT_PARAM, 0.f, 1.f, 0.6f, "Bright", "%", 0.f, 100.f)->description = "Low: the high overtones die at once (nylon, a bass). High: they ring on (steel, a harpsichord).";
		configParam(DAMP_PARAM, 0.f, 1.f, 0.35f, "Damp", " s", 100.f, 0.03f)->description = "How long it still rings after the key is let go, 0.03 to 3 s.";
		configParam(POSITION_PARAM, 0.02f, 0.5f, 0.22f, "Pluck position", "%", 0.f, 100.f)->description = "Where the string is plucked: thin and sharp at the bridge, round and hollow in the middle.";
		configParam(HARD_PARAM, 0.f, 1.f, 0.5f, "Hardness", "%", 0.f, 100.f)->description = "What plucks it: a soft finger or a hard pick.";
		configParam(VELOCITY_PARAM, 0.f, 1.f, 0.7f, "Velocity amount", "%", 0.f, 100.f)->description = "How much VEL changes the loudness and brightness of the pluck.";
		configParam(BOX_PARAM, 0.f, 1.f, 0.5f, "Box", "%", 0.f, 100.f)->description = "The wooden box under the string: 0 = the bare string.";
		configParam(TUNE_PARAM, -1.f, 1.f, 0.f, "Fine tune", " cents", 0.f, 100.f);
		configButton(TEST_PARAM, "Pluck the string");
		configInput(PITCH_INPUT, "V/Oct")->description = "Pitch, 1 V per octave (0 V = C4). Polyphonic: one string per channel.";
		configInput(GATE_INPUT, "Gate")->description = "Its start plucks the string, its end damps it.";
		configInput(VELOCITY_INPUT, "Velocity")->description = "0..10 V, how hard it is plucked.";
		configInput(AUDIO_INPUT, "Audio in")->description = "Any sound that makes the string ring instead of the pluck: drums, noise, a voice. GATE then only holds and damps; without GATE the string is always free.";
		configInput(DECAY_INPUT, "Decay CV")->description = "Adds to DECAY, 10 % per volt.";
		configInput(BRIGHT_INPUT, "Bright CV")->description = "Adds to BRIGHT, 10 % per volt.";
		configInput(POSITION_INPUT, "Position CV")->description = "Moves the pluck, 10 V = from the bridge to the middle. Read when the string is plucked.";
		configInput(DAMP_INPUT, "Damp CV")->description = "Adds to DAMP, 10 % per volt.";
		configOutput(OUT_OUTPUT, "Out")->description = "The string in its box, about ±5 V.";
		configBypass(AUDIO_INPUT, OUT_OUTPUT);
		setRate(48000.f);
	}

	void setRate(float sampleRate) {
		for (int c = 0; c < 16; ++c) {
			strings[c].seed = 77 + c * 991;  // every string is plucked a little differently
			strings[c].init(sampleRate);
		}
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		setRate(e.sampleRate);
	}

	void process(const ProcessArgs& args) override {
		const bool driven = inputs[AUDIO_INPUT].isConnected(), gated = inputs[GATE_INPUT].isConnected();
		const int channels = std::max({1, inputs[PITCH_INPUT].getChannels(), inputs[GATE_INPUT].getChannels()});
		const float tuneV = params[TUNE_PARAM].getValue() / 12.f, box = params[BOX_PARAM].getValue(), amount = params[VELOCITY_PARAM].getValue();
		const bool button = params[TEST_PARAM].getValue() > 0.f, pushed = test.process(button);

		// The times cost a pow each: once for all channels unless a CV is patched
		const bool cv = inputs[DECAY_INPUT].isConnected() || inputs[BRIGHT_INPUT].isConnected() || inputs[DAMP_INPUT].isConnected();
		if (cv || params[DECAY_PARAM].getValue() != lastDecay || params[DAMP_PARAM].getValue() != lastDamp) {
			lastDecay = cv ? -1.f : params[DECAY_PARAM].getValue();
			lastDamp = params[DAMP_PARAM].getValue();
			common.decay = seconds(params[DECAY_PARAM].getValue(), 0.1f, 300.f);
			common.damp = seconds(lastDamp, 0.03f, 100.f);
		}
		common.bright = params[BRIGHT_PARAM].getValue();
		common.hard = params[HARD_PARAM].getValue();

		for (int c = 0; c < channels; ++c) {
			jxmp::StringVoice::Settings s = common;
			if (cv) {
				s.decay = seconds(params[DECAY_PARAM].getValue() + inputs[DECAY_INPUT].getPolyVoltage(c) / 10.f, 0.1f, 300.f);
				s.bright = params[BRIGHT_PARAM].getValue() + inputs[BRIGHT_INPUT].getPolyVoltage(c) / 10.f;
				s.damp = seconds(params[DAMP_PARAM].getValue() + inputs[DAMP_INPUT].getPolyVoltage(c) / 10.f, 0.03f, 100.f);
			}
			const float pitch = inputs[PITCH_INPUT].getPolyVoltage(c) + tuneV;
			if (pitch != lastPitch[c]) {
				lastPitch[c] = pitch;
				freq[c] = dsp::FREQ_C4 * std::pow(2.f, math::clamp(pitch, -10.f, 10.f));
			}
			const bool struck = gates[c].process(inputs[GATE_INPUT].getPolyVoltage(c), 0.1f, 1.f) && !driven;
			if (struck || (pushed && c == 0)) {
				const float hit = inputs[VELOCITY_INPUT].isConnected() && struck ? math::clamp(inputs[VELOCITY_INPUT].getPolyVoltage(c) / 10.f, 0.f, 1.f) : 0.8f;
				s.position = params[POSITION_PARAM].getValue() + inputs[POSITION_INPUT].getPolyVoltage(c) / 10.f * 0.48f;
				strings[c].pluck(freq[c], 0.8f + (hit - 0.8f) * amount, s);
				shown = c;
				flash = 1.f;
				showPosition = math::clamp(s.position, 0.02f, 0.5f);
			}
			const bool held = gates[c].isHigh() || (c == 0 && button) || (driven && !gated);
			const float in = driven ? inputs[AUDIO_INPUT].getPolyVoltage(c) : 0.f;
			const float v = strings[c].process(freq[c], held, s, in);
			outputs[OUT_OUTPUT].setVoltage(math::clamp(boxes[c].process(v, box, args.sampleRate), -12.f, 12.f), c);
			if (c == shown) {
				const float level = std::min(std::fabs(v) / 5.f, 1.f);
				swing = level > swing ? level : swing * (1.f - 3.f * args.sampleTime);
				showSwing = swing;
				showPitch = pitch;
			}
		}
		outputs[OUT_OUTPUT].setChannels(channels);
		// One clear blink per pluck, by hand or from a gate
		flash = std::max(flash - args.sampleTime / 0.15f, 0.f);
		lights[TEST_LIGHT].setBrightness(button ? 1.f : flash);
	}

private:
	jxmp::StringVoice::Settings common;
	float lastDecay = -1.f, lastDamp = -1.f;
	float lastPitch[16] = {NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN}, freq[16] = {};
};

/** The string as it swings, slowed down for the eye; the mark under it shows where it is plucked */
struct StringDisplay : widget::TransparentWidget {
	Str* module = nullptr;

	void draw(const DrawArgs& args) override {
		namespace st = jxmp::style;
		NVGcontext* const vg = args.vg;
		const NVGcolor lit = st::vfdTint(nvgRGB(0xd4, 0x9a, 0x5c));
		st::vfdWindow(vg, box.size, lit);
		const float pos = module ? module->showPosition.load() : 0.22f, level = module ? std::sqrt(module->showSwing.load()) : 0.8f;
		const float x0 = mm2px(3.f), x1 = box.size.x - mm2px(3.f), y = box.size.y * 0.5f, high = box.size.y * 0.32f * level;
		// The corner of a plucked string, a little rounded
		float shape[49], top = 1e-6f;
		for (int i = 0; i <= 48; ++i) {
			shape[i] = 0.f;
			for (int n = 1; n <= 8; ++n)
				shape[i] += std::sin(float(M_PI) * n * pos) / (n * n) * std::sin(float(M_PI) * n * i / 48.f);
			top = std::max(top, std::fabs(shape[i]));
		}
		const float now = module ? std::cos(float(system::getTime() * 2. * M_PI * 3. - std::floor(system::getTime() * 3.) * 2. * M_PI)) : 1.f;
		const float at[6] = {-1.f, -0.6f, -0.2f, 0.2f, 0.6f, 1.f};
		for (int k = 0; k <= 6; ++k) {
			const float g = (k < 6 ? at[k] : now) * high / top;
			nvgBeginPath(vg);
			for (int i = 0; i <= 48; ++i) {
				const float px = x0 + (x1 - x0) * i / 48.f, py = y - g * shape[i];
				i ? nvgLineTo(vg, px, py) : nvgMoveTo(vg, px, py);
			}
			nvgStrokeWidth(vg, k < 6 ? 0.7f : 1.5f);
			nvgStrokeColor(vg, nvgRGBAf(lit.r, lit.g, lit.b, k < 6 ? 0.22f : 1.f));
			nvgStroke(vg);
		}
		for (const float x : {x0, x1}) {
			nvgBeginPath(vg);
			nvgCircle(vg, x, y, 1.8f);
			nvgFillColor(vg, st::legend());
			nvgFill(vg);
		}
		const float px = x0 + (x1 - x0) * pos, py = box.size.y - mm2px(1.9f);
		nvgBeginPath(vg);
		nvgMoveTo(vg, px, py - 5.f);
		nvgLineTo(vg, px - 3.f, py);
		nvgLineTo(vg, px + 3.f, py);
		nvgClosePath(vg);
		nvgFillColor(vg, lit);
		nvgFill(vg);
		static const char* const names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
		const float volts = module ? module->showPitch.load() : -0.25f;
		const int note = 60 + (int) std::round(math::clamp(std::isfinite(volts) ? volts : 0.f, -5.f, 5.f) * 12.f);
		st::text(vg, math::Vec(box.size.x - mm2px(2.2f), mm2px(3.4f)), string::f("%s%d", names[note % 12], note / 12 - 1), 9.f, lit, st::FONT_LABEL,
		         NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, 0.3f);
		st::vfdGlare(vg, box.size);
	}
};

struct StrWidget : JXMPModuleWidget {
	StrWidget(Str* const module) {
		setup(module, "JX-STR", nvgRGB(0xd4, 0x9a, 0x5c), 14);

		// Front: JXMP style
		namespace st = jxmp::style;
		styled();
		const float xs[3] = {15.f, 35.56f, 56.1f}, size = 7.5f;
		const std::vector<st::Mark> percent = {{0.f, "0"}, {0.25f, ""}, {0.5f, ""}, {0.75f, ""}, {1.f, "100"}};

		section(4.f, 20.5f, 63.12f, 50.f, "STRING");
		StringDisplay* const d = new StringDisplay;
		d->module = module;
		d->box = math::Rect(mm2px(math::Vec(5.5f, 24.f)), mm2px(math::Vec(60.1f, 20.f)));
		addChild(d);
		label(math::Vec(xs[0], 49.f), "DECAY", size);
		knob(math::Vec(xs[0], 60.f), Str::DECAY_PARAM, 12.f, st::CAP_MAIN, 0.f, 1.f, {{0.f, ".1s"}, {0.25f, ""}, {0.5f, ""}, {0.75f, ""}, {1.f, "30s"}});
		label(math::Vec(xs[1], 49.f), "BRIGHT", size);
		knob(math::Vec(xs[1], 60.f), Str::BRIGHT_PARAM, 9.f, st::CAP_WHITE, 0.f, 1.f, percent);
		label(math::Vec(xs[2], 49.f), "DAMP", size);
		knob(math::Vec(xs[2], 60.f), Str::DAMP_PARAM, 9.f, st::CAP_WHITE, 0.f, 1.f, {{0.f, "SHORT"}, {0.25f, ""}, {0.5f, ""}, {0.75f, ""}, {1.f, "LONG"}});

		section(4.f, 73.5f, 63.12f, 21.f, "PLUCK");
		label(math::Vec(xs[0], 78.f), "POSITION", size);
		knob(math::Vec(xs[0], 87.f), Str::POSITION_PARAM, 9.f, st::CAP_WHITE, 0.02f, 0.5f, {{0.02f, "BRIDGE"}, {0.14f, ""}, {0.26f, ""}, {0.38f, ""}, {0.5f, "MID"}});
		label(math::Vec(xs[1], 78.f), "HARD", size);
		knob(math::Vec(xs[1], 87.f), Str::HARD_PARAM, 9.f, st::CAP_WHITE, 0.f, 1.f, {{0.f, "FINGER"}, {0.25f, ""}, {0.5f, ""}, {0.75f, ""}, {1.f, "PICK"}});
		label(math::Vec(xs[2], 78.f), "VELOCITY", size);
		knob(math::Vec(xs[2], 87.f), Str::VELOCITY_PARAM, 9.f, st::CAP_GREY, 0.f, 1.f, percent);

		section(4.f, 98.f, 63.12f, 19.5f, "BODY");
		label(math::Vec(xs[0], 102.f), "BOX", size);
		knob(math::Vec(xs[0], 109.5f), Str::BOX_PARAM, 7.f, st::CAP_WHITE, 0.f, 1.f, percent);
		label(math::Vec(xs[1], 102.f), "TUNE", size);
		knob(math::Vec(xs[1], 109.5f), Str::TUNE_PARAM, 7.f, st::CAP_GREY, -1.f, 1.f, {{-1.f, "-1"}, {-0.5f, ""}, {0.f, ""}, {0.5f, ""}, {1.f, "+1"}});
		label(math::Vec(xs[2], 102.f), "PLUCK", size);
		addParam(createLightParamCentered<VCVLightBezel<WhiteLight>>(mm2px(math::Vec(xs[2], 109.5f)), module, Str::TEST_PARAM, Str::TEST_LIGHT));

		// Back: sockets
		for (int i = 0; i < 4; ++i) {
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(14.f, 38.f + i * 20.f)), module, Str::PITCH_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(35.f, 38.f + i * 20.f)), module, Str::DECAY_INPUT + i));
		}
		addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(57.f, 38.f)), module, Str::OUT_OUTPUT));
	}
};

} // namespace

Model* modelJXMPString = createModel<Str, StrWidget>("String");
