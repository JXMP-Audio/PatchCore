/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-VOX: vocoder. VOICE (a microphone, a recording, drums) shapes the CARRIER; without a carrier it plays saws of its
 * own from V/OCT, so a chord sings what you say.
 */

#include "GridWidget.hpp"
#include "dsp/Vocoder.hpp"

namespace {

namespace vx = jxmp::vox;
const NVGcolor kViolet = nvgRGB(0xe0, 0x5c, 0xff);

struct Vox : engine::Module {
	enum ParamIds { FORMANT_PARAM, RELEASE_PARAM, HISS_PARAM, WIDTH_PARAM, DRY_PARAM, LEVEL_PARAM, GAIN_PARAM, OCTAVE_PARAM, FREEZE_PARAM, NUM_PARAMS };
	enum InputIds { VOICE_INPUT, CARRIER_INPUT, PITCH_INPUT, GATE_INPUT, FORMANT_INPUT, FREEZE_INPUT, NUM_INPUTS };
	enum OutputIds { OUT_L_OUTPUT, OUT_R_OUTPUT, NUM_OUTPUTS };
	enum LightIds { FREEZE_LIGHT, NUM_LIGHTS };

	vx::Vocoder vocoder;
	vx::Saw saws[16];

	Vox() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(FORMANT_PARAM, -12.f, 12.f, 0.f, "Formant", " semitones")->description = "Moves the vowels, not the notes: down is a giant, up is a dwarf.";
		configParam(RELEASE_PARAM, 0.f, 1.f, 0.3f, "Release", " ms", 40.f, 10.f)->description = "How fast the bands close: short is crisp speech, long smears the words into a pad.";
		configParam(HISS_PARAM, 0.f, 1.f, 0.5f, "Hiss", "%", 0.f, 100.f)->description = "Noise in the high bands. It carries S, T and F, so the words can be understood.";
		configParam(WIDTH_PARAM, 0.f, 1.f, 0.4f, "Width", "%", 0.f, 100.f)->description = "Spreads the bands between left and right.";
		configParam(DRY_PARAM, 0.f, 1.f, 0.f, "Voice", "%", 0.f, 100.f)->description = "The voice itself, added to the output.";
		configParam(LEVEL_PARAM, 0.f, 1.f, 0.8f, "Level", "%", 0.f, 100.f)->description = "Loudness of the vocoder.";
		configParam(GAIN_PARAM, 0.f, 30.f, 0.f, "Voice gain", " dB")->description = "For quiet microphones: turn it up until the bars reach the upper half.";
		configSwitch(OCTAVE_PARAM, -2.f, 2.f, 0.f, "Octave", {"-2", "-1", "0", "+1", "+2"})->description = "Octave of the built-in saws. Has no effect with a cable in CARRIER.";
		configSwitch(FREEZE_PARAM, 0.f, 1.f, 0.f, "Freeze", {"Off", "On"})->description = "Holds the sound of this moment: the vowel stays as long as the synth plays.";
		configInput(VOICE_INPUT, "Voice")->description = "What speaks: a microphone (OUT of Host Audio), a recording from JX-SMPL, drums...";
		configInput(CARRIER_INPUT, "Carrier")->description = "What is made to speak: any rich synth sound. Empty: built-in saws play V/OCT.";
		configInput(PITCH_INPUT, "V/Oct")->description = "Notes of the built-in saws, polyphonic.";
		configInput(GATE_INPUT, "Gate")->description = "Lets the built-in saws sound while a key is held. Empty: they always do.";
		configInput(FORMANT_INPUT, "Formant CV")->description = "Moves FORMANT, 12 semitones per 5 V.";
		configInput(FREEZE_INPUT, "Freeze")->description = "A gate freezes while it is high.";
		configOutput(OUT_L_OUTPUT, "Out L")->description = "Left side of the result.";
		configOutput(OUT_R_OUTPUT, "Out R")->description = "Right side of the result.";
		configBypass(VOICE_INPUT, OUT_L_OUTPUT);
		configBypass(VOICE_INPUT, OUT_R_OUTPUT);
		slow.setDivision(16);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override { vocoder.setSampleRate(e.sampleRate); }

	void process(const ProcessArgs& args) override {
		vocoder.setSampleRate(args.sampleRate);
		if (slow.process()) {
			set.formant = math::clamp(params[FORMANT_PARAM].getValue() + inputs[FORMANT_INPUT].getVoltage() * 2.4f, -24.f, 24.f);
			set.release = 0.01f * std::pow(40.f, params[RELEASE_PARAM].getValue());
			set.hiss = params[HISS_PARAM].getValue();
			set.width = params[WIDTH_PARAM].getValue();
			set.freeze = params[FREEZE_PARAM].getValue() > 0.5f || inputs[FREEZE_INPUT].getVoltage() >= 1.f;
			gain = std::pow(10.f, params[GAIN_PARAM].getValue() / 20.f);
			lights[FREEZE_LIGHT].setBrightness(set.freeze);
			for (int c = 0; c < 16; ++c) {
				const float volts = inputs[PITCH_INPUT].getPolyVoltage(c) + std::round(params[OCTAVE_PARAM].getValue());
				freq[c] = dsp::FREQ_C4 * std::pow(2.f, math::clamp(std::isfinite(volts) ? volts : 0.f, -8.f, 6.f));
			}
		}
		const float voice = inputs[VOICE_INPUT].getVoltageSum() * gain;
		float carrier = 0.f;
		if (inputs[CARRIER_INPUT].isConnected())
			carrier = inputs[CARRIER_INPUT].getVoltageSum();
		else {
			const int n = std::max(1, std::max(inputs[PITCH_INPUT].getChannels(), inputs[GATE_INPUT].getChannels()));
			for (int c = 0; c < n; ++c)
				carrier += saws[c].process(freq[c], !inputs[GATE_INPUT].isConnected() || inputs[GATE_INPUT].getPolyVoltage(c) >= 1.f, args.sampleTime);
			carrier *= 0.8f / std::sqrt((float) n);  // a chord as loud as one note
		}
		float l, r;
		vocoder.process(voice, carrier, set, &l, &r);
		const float level = params[LEVEL_PARAM].getValue() * 1.25f, dry = math::clamp(voice, -12.f, 12.f) * params[DRY_PARAM].getValue();
		outputs[OUT_L_OUTPUT].setVoltage(math::clamp(l * level + dry, -12.f, 12.f));
		outputs[OUT_R_OUTPUT].setVoltage(math::clamp(r * level + dry, -12.f, 12.f));
	}

private:
	vx::Settings set;
	dsp::ClockDivider slow;
	float freq[16] = {}, gain = 1.f;
};

/** Twenty bars: how open the bands are */
struct VoxWindow : JXMPWindow {
	Vox* module = nullptr;
	float shown[vx::kBands] = {};

	VoxWindow() { color = kViolet; }
	void lit(NVGcontext* vg) override {
		const NVGcolor on = jxmp::style::vfdTint(kViolet);
		const float x0 = mm2px(3.f), w = (box.size.x - 2 * x0) / vx::kBands, bottom = box.size.y - mm2px(2.4f);
		const int cells = 12;
		const float h = (bottom - mm2px(2.4f)) / cells;
		static const float demo[vx::kBands] = {.3f, .5f, .8f, .9f, .7f, .5f, .55f, .8f, .95f, .75f, .5f, .35f, .4f, .6f, .7f, .5f, .3f, .25f, .35f, .2f};
		for (int k = 0; k < vx::kBands; ++k) {
			const float level = module ? math::clamp(0.5f + 0.22f * std::log10(std::max(module->vocoder.level[k], 1e-5f)) * 1.6f, 0.f, 1.f) : demo[k];
			shown[k] = std::max(level, shown[k] - 0.025f);
			for (int i = 0; i < cells; ++i) {
				const bool lit = i < (int) std::round(level * cells), top = i == (int) std::round(shown[k] * cells) - 1;
				nvgBeginPath(vg);
				nvgRect(vg, x0 + k * w + 0.8f, bottom - (i + 1) * h + 0.7f, w - 1.6f, h - 1.4f);
				nvgFillColor(vg, color::alpha(i >= cells - 2 ? nvgRGB(0xff, 0xc8, 0x6a) : on, lit ? 0.95f : top ? 0.6f : 0.08f));
				nvgFill(vg);
			}
		}
	}
};

struct VoxWidget : JXMPGridWidget {
	VoxWidget(Vox* const module) {
		grid(module, "JX-VOX", kViolet, "VOICE", "SOUND", "INPUT");
		window<VoxWindow>(module);
		cell(0, 0, "FORMANT", Vox::FORMANT_PARAM, -12.f, 12.f, {{-12.f, "-12"}, {-6.f, ""}, {0.f, ""}, {6.f, ""}, {12.f, "+12"}});
		cell(0, 1, "RELEASE", Vox::RELEASE_PARAM, 0.f, 1.f, ends("10ms", "400"));
		cell(0, 2, "HISS", Vox::HISS_PARAM, 0.f, 1.f, percent());
		cell(1, 0, "WIDTH", Vox::WIDTH_PARAM, 0.f, 1.f, percent());
		cell(1, 1, "VOICE", Vox::DRY_PARAM, 0.f, 1.f, percent());
		cell(1, 2, "LEVEL", Vox::LEVEL_PARAM, 0.f, 1.f, percent());
		cell(2, 0, "GAIN", Vox::GAIN_PARAM, 0.f, 30.f, {{0.f, "0"}, {10.f, ""}, {20.f, ""}, {30.f, "30dB"}});
		cell(2, 1, "OCTAVE", Vox::OCTAVE_PARAM, -2.f, 2.f, {{-2.f, "-2"}, {-1.f, ""}, {0.f, ""}, {1.f, ""}, {2.f, "+2"}}, jxmp::style::CAP_BLACK);
		name(2, 2, "FREEZE");
		addParam(createLightParamCentered<VCVLightBezelLatch<WhiteLight>>(mm2px(place(2, 2)), module, Vox::FREEZE_PARAM, Vox::FREEZE_LIGHT));
		sockets(module, {Vox::VOICE_INPUT, Vox::CARRIER_INPUT, Vox::PITCH_INPUT, Vox::GATE_INPUT}, {Vox::FORMANT_INPUT, Vox::FREEZE_INPUT}, {Vox::OUT_L_OUTPUT, Vox::OUT_R_OUTPUT});
	}
};

} // namespace

Model* modelJXMPVocoder = createModel<Vox, VoxWidget>("Vocoder");
