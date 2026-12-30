/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-BELL: struck wood, metal, glass and bowls. A gate strikes, V/OCT tunes; AUDIO IN makes it ring from any sound.
 * Polyphonic.
 */

#include "GridWidget.hpp"
#include "dsp/Bell.hpp"

namespace {

namespace bl = jxmp::bell;
const NVGcolor kGold = nvgRGB(0xe8, 0xc4, 0x58);

struct Bell : engine::Module {
	enum ParamIds { DECAY_PARAM, MATERIAL_PARAM, BRIGHT_PARAM, POSITION_PARAM, HARD_PARAM, VELOCITY_PARAM, DAMP_PARAM, TUNE_PARAM, TEST_PARAM, NUM_PARAMS };
	enum InputIds { PITCH_INPUT, GATE_INPUT, VELOCITY_INPUT, AUDIO_INPUT, DECAY_INPUT, BRIGHT_INPUT, POSITION_INPUT, MATERIAL_INPUT, NUM_INPUTS };
	enum OutputIds { OUT_OUTPUT, NUM_OUTPUTS };
	enum LightIds { TEST_LIGHT, NUM_LIGHTS };

	bl::Voice voices[16];
	/** For the window: the voice struck last */
	int shown = 0, material = 1;

	Bell() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(DECAY_PARAM, 0.f, 1.f, 0.6f, "Decay", " s", 100.f, 0.1f)->description = "How long it rings, 0.1 to 10 s. Wood rings shorter, bells and bowls longer.";
		configSwitch(MATERIAL_PARAM, 0.f, bl::kMaterials - 1.f, 1.f, "Material", {"Wood (marimba)", "Vibes (vibraphone)", "Kalimba", "Glass", "Bell", "Bowl"});
		configParam(BRIGHT_PARAM, 0.f, 1.f, 0.5f, "Bright", "%", 0.f, 100.f)->description = "How strong the high tones are and how long they ring.";
		configParam(POSITION_PARAM, 0.f, 1.f, 0.35f, "Position", "%", 0.f, 100.f)->description = "Where it is struck: round in the middle, thinner near the edge.";
		configParam(HARD_PARAM, 0.f, 1.f, 0.5f, "Hardness", "%", 0.f, 100.f)->description = "The mallet: soft felt to hard wood.";
		configParam(VELOCITY_PARAM, 0.f, 1.f, 0.7f, "Velocity amount", "%", 0.f, 100.f)->description = "How much VEL changes the loudness and brightness of the blow.";
		configParam(DAMP_PARAM, 0.f, 1.f, 1.f, "Damp", " s", 200.f, 0.05f)->description = "How long it rings after the key is let go, 0.05 to 10 s. At the right end the key does not matter.";
		configParam(TUNE_PARAM, -1.f, 1.f, 0.f, "Fine tune", " cents", 0.f, 100.f);
		configButton(TEST_PARAM, "Strike");
		configInput(PITCH_INPUT, "V/Oct")->description = "Pitch, 1 V per octave (0 V = C4). Polyphonic.";
		configInput(GATE_INPUT, "Gate")->description = "Its start strikes, its end damps.";
		configInput(VELOCITY_INPUT, "Velocity")->description = "0..10 V, how hard it is struck.";
		configInput(AUDIO_INPUT, "Audio in")->description = "Any sound that makes it ring, together with the mallet: drums, clicks, a voice.";
		configInput(DECAY_INPUT, "Decay CV")->description = "Adds to DECAY, 10 % per volt.";
		configInput(BRIGHT_INPUT, "Bright CV")->description = "Adds to BRIGHT, 10 % per volt.";
		configInput(POSITION_INPUT, "Position CV")->description = "Adds to POSITION, 10 % per volt.";
		configInput(MATERIAL_INPUT, "Material CV")->description = "Chooses the material, 1 V per step.";
		configOutput(OUT_OUTPUT, "Out")->description = "About ±5 V.";
		configBypass(AUDIO_INPUT, OUT_OUTPUT);
		slow.setDivision(32);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		for (bl::Voice& v : voices)
			v.setSampleRate(e.sampleRate);
	}

	void process(const ProcessArgs& args) override {
		const int channels = std::max({1, inputs[PITCH_INPUT].getChannels(), inputs[GATE_INPUT].getChannels()});
		const bool button = params[TEST_PARAM].getValue() > 0.f, pushed = test.process(button), driven = inputs[AUDIO_INPUT].isConnected();
		const bool fresh = slow.process();
		if (fresh) {
			material = math::clamp((int) std::round(params[MATERIAL_PARAM].getValue() + inputs[MATERIAL_INPUT].getVoltage()), 0, bl::kMaterials - 1);
			const float damp = params[DAMP_PARAM].getValue();
			dampTime = damp >= 0.999f ? 1e6f : 0.05f * std::pow(200.f, damp);
		}
		const float amount = params[VELOCITY_PARAM].getValue(), tune = params[TUNE_PARAM].getValue() / 12.f;
		for (int c = 0; c < channels; ++c) {
			voices[c].setSampleRate(args.sampleRate);
			const float volts = inputs[PITCH_INPUT].getPolyVoltage(c) + tune;
			if (volts != pitch[c]) {
				pitch[c] = volts;
				freq[c] = dsp::FREQ_C4 * std::pow(2.f, math::clamp(std::isfinite(volts) ? volts : 0.f, -6.f, 6.f));
			}
			const bool struck = gates[c].process(inputs[GATE_INPUT].getPolyVoltage(c), 0.1f, 1.f) || (pushed && c == 0);
			bl::Settings& s = set[c];
			if (fresh || struck) {
				s.material = material;
				s.damp = dampTime;
				s.decay = 0.1f * std::pow(100.f, math::clamp(params[DECAY_PARAM].getValue() + inputs[DECAY_INPUT].getPolyVoltage(c) / 10.f, 0.f, 1.f));
				s.bright = math::clamp(params[BRIGHT_PARAM].getValue() + inputs[BRIGHT_INPUT].getPolyVoltage(c) / 10.f, 0.f, 1.f);
				s.position = math::clamp(params[POSITION_PARAM].getValue() + inputs[POSITION_INPUT].getPolyVoltage(c) / 10.f, 0.f, 1.f);
				s.hard = params[HARD_PARAM].getValue();
			}
			if (struck) {
				const float hit = inputs[VELOCITY_INPUT].isConnected() && !pushed ? math::clamp(inputs[VELOCITY_INPUT].getPolyVoltage(c) / 10.f, 0.f, 1.f) : 0.8f;
				voices[c].strike(s, freq[c], 0.8f + (hit - 0.8f) * amount);
				shown = c;
			}
			const bool held = gates[c].isHigh() || (c == 0 && button) || !inputs[GATE_INPUT].isConnected();
			const float v = voices[c].process(freq[c], held, s, driven ? inputs[AUDIO_INPUT].getPolyVoltage(c) : 0.f);
			outputs[OUT_OUTPUT].setVoltage(math::clamp(v, -12.f, 12.f), c);
		}
		outputs[OUT_OUTPUT].setChannels(channels);
		lights[TEST_LIGHT].setBrightnessSmooth(button, args.sampleTime);
	}

private:
	bl::Settings set[16];
	dsp::SchmittTrigger gates[16];
	dsp::BooleanTrigger test;
	dsp::ClockDivider slow;
	float dampTime = 1e6f, freq[16] = {}, pitch[16] = {NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN};
};

/** Its tones as lines from low to high; each shines as long as it rings */
struct BellWindow : JXMPWindow {
	Bell* module = nullptr;

	BellWindow() { color = kGold; }
	void lit(NVGcontext* vg) override {
		const NVGcolor on = jxmp::style::vfdTint(kGold);
		const bl::Material& m = bl::material(module ? module->material : 4);
		const float x0 = mm2px(5.f), x1 = box.size.x - mm2px(5.f), h = box.size.y, floor = h * 0.8f;
		nvgBeginPath(vg);
		nvgMoveTo(vg, mm2px(2.5f), floor);
		nvgLineTo(vg, box.size.x - mm2px(2.5f), floor);
		nvgStrokeWidth(vg, 0.8f);
		nvgStrokeColor(vg, color::alpha(on, 0.4f));
		nvgStroke(vg);
		for (int k = 0; k < bl::kModes && m.ratio[k] > 0.f; ++k) {
			// 0.45 to 20 times the note, evenly in pitch
			const float x = x0 + (x1 - x0) * std::log(m.ratio[k] / 0.45f) / std::log(45.f);
			const float now = module ? math::clamp(0.62f + 0.3f * std::log10(std::max(module->voices[module->shown].energy(k), 1e-4f)), 0.f, 1.f) : std::pow(m.loud[k], 0.45f);
			const float rest = 0.12f + 0.16f * std::pow(m.loud[k], 0.45f), tall = std::max(rest * 0.5f, now) * h * 0.66f;
			for (int pass = 0; pass < 2; ++pass) {
				nvgBeginPath(vg);
				nvgMoveTo(vg, x, floor);
				nvgLineTo(vg, x, floor - tall);
				nvgLineCap(vg, NVG_ROUND);
				nvgStrokeWidth(vg, pass ? 2.f : 6.f);
				nvgStrokeColor(vg, color::alpha(on, (pass ? 1.f : 0.2f) * std::max(0.25f, now)));
				nvgStroke(vg);
			}
			nvgBeginPath(vg);
			nvgCircle(vg, x, floor - tall, 2.6f);
			nvgFillColor(vg, color::alpha(nvgRGB(0xff, 0xf6, 0xd8), std::max(0.3f, now)));
			nvgFill(vg);
		}
		jxmp::style::vfdText(vg, math::Vec(box.size.x - mm2px(2.4f), h * 0.17f), m.name, 8.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, on);
	}
};

struct BellWidget : JXMPGridWidget {
	BellWidget(Bell* const module) {
		grid(module, "JX-BELL", kGold, "BODY", "MALLET", "KEY");
		window<BellWindow>(module);
		cell(0, 0, "DECAY", Bell::DECAY_PARAM, 0.f, 1.f, ends(".1s", "10s"));
		cell(0, 1, "MATERIAL", Bell::MATERIAL_PARAM, 0.f, 5.f, {{0.f, "WOOD"}, {1.f, ""}, {2.f, ""}, {3.f, ""}, {4.f, ""}, {5.f, "BOWL"}}, jxmp::style::CAP_BLACK);
		cell(0, 2, "BRIGHT", Bell::BRIGHT_PARAM, 0.f, 1.f, percent());
		cell(1, 0, "POSITION", Bell::POSITION_PARAM, 0.f, 1.f, ends("MID", "EDGE"));
		cell(1, 1, "HARD", Bell::HARD_PARAM, 0.f, 1.f, ends("FELT", "WOOD"));
		cell(1, 2, "VELOCITY", Bell::VELOCITY_PARAM, 0.f, 1.f, percent(), jxmp::style::CAP_GREY);
		cell(2, 0, "DAMP", Bell::DAMP_PARAM, 0.f, 1.f, ends("SHORT", "OFF"));
		cell(2, 1, "TUNE", Bell::TUNE_PARAM, -1.f, 1.f, {{-1.f, "-1"}, {-0.5f, ""}, {0.f, ""}, {0.5f, ""}, {1.f, "+1"}}, jxmp::style::CAP_GREY);
		name(2, 2, "TEST");
		addParam(createLightParamCentered<VCVLightBezel<WhiteLight>>(mm2px(place(2, 2)), module, Bell::TEST_PARAM, Bell::TEST_LIGHT));
		sockets(module, {Bell::PITCH_INPUT, Bell::GATE_INPUT, Bell::VELOCITY_INPUT, Bell::AUDIO_INPUT}, {Bell::DECAY_INPUT, Bell::BRIGHT_INPUT, Bell::POSITION_INPUT, Bell::MATERIAL_INPUT}, {Bell::OUT_OUTPUT});
	}
};

} // namespace

Model* modelJXMPBell = createModel<Bell, BellWidget>("Bell");
