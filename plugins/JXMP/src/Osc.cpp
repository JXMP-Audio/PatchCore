/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-OSC: VCO with octave switch, shape morph, sub oscillator and unison.
 * Oscillator core and pitch handling based on VCV Fundamental's VCO (GPL-3.0-or-later).
 */

#include "JXMPWidget.hpp"
#include "dsp/Osc.hpp"
#include "dsp/OscillatorCore.hpp"

namespace {

using simd::float_4;
typedef jxmp::VoltageControlledOscillator<16, 16, float_4> Oscillator;

struct Osc : engine::Module {
	enum ParamIds {
		SYNC_PARAM, FREQ_PARAM, FM_PARAM, PW_PARAM, PW_CV_PARAM, LINEAR_PARAM,
		OCTAVE_PARAM, MORPH_PARAM, MORPH_CV_PARAM, SUB_LEVEL_PARAM, SUB_OCT_PARAM, VOICES_PARAM, DETUNE_PARAM,
		NUM_PARAMS
	};
	enum InputIds { PITCH_INPUT, FM_INPUT, SYNC_INPUT, PW_INPUT, MORPH_INPUT, NUM_INPUTS };
	enum OutputIds { SIN_OUTPUT, TRI_OUTPUT, SAW_OUTPUT, SQR_OUTPUT, SUB_OUTPUT, MIX_OUTPUT, NUM_OUTPUTS };
	enum LightIds { NUM_LIGHTS };

	/** Up to 7 unison voices per channel, 4 per SIMD oscillator */
	Oscillator osc[16][2];
	jxmp::SubDivider sub[16];
	jxmp::FmCoupling fmCoupling[16];

	Osc() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configSwitch(SYNC_PARAM, 0.f, 1.f, 1.f, "Sync mode", {"Soft", "Hard"});
		configParam(FREQ_PARAM, -54.f, 54.f, 0.f, "Frequency", " Hz", dsp::FREQ_SEMITONE, dsp::FREQ_C4);
		configParam(FM_PARAM, -1.f, 1.f, 0.f, "Frequency modulation", "%", 0.f, 100.f);
		configParam(PW_PARAM, 0.01f, 0.99f, 0.5f, "Pulse width", "%", 0.f, 100.f);
		configParam(PW_CV_PARAM, -1.f, 1.f, 0.f, "Pulse width modulation", "%", 0.f, 100.f);
		configSwitch(LINEAR_PARAM, 0.f, 1.f, 0.f, "FM mode", {"1V/octave", "Linear"});
		configParam(OCTAVE_PARAM, -2.f, 2.f, 0.f, "Octave")->snapEnabled = true;
		configParam(MORPH_PARAM, 0.f, 3.f, 0.f, "Morph (sine, triangle, saw, square)");
		configParam(MORPH_CV_PARAM, -1.f, 1.f, 0.f, "Morph CV", "%", 0.f, 100.f);
		configParam(SUB_LEVEL_PARAM, 0.f, 1.f, 0.f, "Sub level in mix", "%", 0.f, 100.f);
		configSwitch(SUB_OCT_PARAM, 0.f, 1.f, 0.f, "Sub octave", {"-1 octave", "-2 octaves"});
		configParam(VOICES_PARAM, 1.f, 7.f, 1.f, "Unison voices")->snapEnabled = true;
		configParam(DETUNE_PARAM, 0.f, 50.f, 15.f, "Unison detune", " cents");
		configInput(PITCH_INPUT, "V/Oct")->description = "Pitch, 1 V per octave (0 V = C4). Polyphonic: one oscillator per channel.";
		configInput(FM_INPUT, "FM")->description = "Frequency modulation, amount set by the FM knob. EXP: in octaves per volt, LIN: linear through-zero FM for audio-rate modulators, stays in tune at any depth, also with chained modulators and feedback (bells, metal), same timbre on every key. LIN ignores constant and very slow voltages (below about 10 Hz): use EXP for vibrato and pitch sweeps.";
		configInput(SYNC_INPUT, "Sync")->description = "Sync: a rising signal restarts the cycle (HARD) or reverses it (SOFT).";
		configInput(PW_INPUT, "PWM")->description = "Pulse width CV for the square, amount set by the PWM knob.";
		configInput(MORPH_INPUT, "Morph")->description = "Morph CV: moves the MIX output through sine, triangle, saw and square, amount set by MORPH CV.";
		configOutput(SIN_OUTPUT, "Sin")->description = "Sine wave, ±5 V (all unison voices summed).";
		configOutput(TRI_OUTPUT, "Tri")->description = "Triangle wave, ±5 V.";
		configOutput(SAW_OUTPUT, "Saw")->description = "Sawtooth wave, 10 V peak to peak, centred on 0 V (no DC).";
		configOutput(SQR_OUTPUT, "Sqr")->description = "Square / pulse wave, ±5 V, width set by PW.";
		configOutput(SUB_OUTPUT, "Sub")->description = "Sub oscillator on its own: a square one or two octaves down (SUB OCT), always at full level.";
		configOutput(MIX_OUTPUT, "Mix")->description = "The morphed shape (MORPH) plus the sub oscillator at the SUB LEVEL.";
	}

	void process(const ProcessArgs& args) override {
		const float freqParam = params[FREQ_PARAM].getValue() / 12.f + params[OCTAVE_PARAM].getValue();
		const float fmParam = params[FM_PARAM].getValue();
		const float pwParam = params[PW_PARAM].getValue();
		const float pwCvParam = params[PW_CV_PARAM].getValue();
		const bool linear = params[LINEAR_PARAM].getValue() > 0.f;
		const bool soft = params[SYNC_PARAM].getValue() <= 0.f;
		const int subOct = params[SUB_OCT_PARAM].getValue() > 0.5f ? 2 : 1;
		const float subLevel = params[SUB_LEVEL_PARAM].getValue();

		float offsets[8];
		const int voices = jxmp::unisonOffsets((int) params[VOICES_PARAM].getValue(), params[DETUNE_PARAM].getValue(), offsets);
		const float norm = 1.f / std::sqrt((float) voices);
		const int channels = std::max(inputs[PITCH_INPUT].getChannels(), 1);

		for (int c = 0; c < channels; ++c) {
			const float pitchIn = inputs[PITCH_INPUT].getVoltage(c);
			float fmIn = inputs[FM_INPUT].getPolyVoltage(c);
			if (linear)
				fmIn = fmCoupling[c].process(fmIn, args.sampleTime);
			const float pw = pwParam + inputs[PW_INPUT].getPolyVoltage(c) / 10.f * pwCvParam;
			const float_4 sync(inputs[SYNC_INPUT].getPolyVoltage(c));
			float sum[4] = {};

			for (int g = 0; g * 4 < voices; ++g) {
				Oscillator& o = osc[c][g];
				const int lanes = std::min(4, voices - g * 4);
				o.channels = lanes;
				o.analog = true;
				o.soft = soft;

				float_4 detune;
				for (int l = 0; l < 4; ++l)
					detune[l] = l < lanes ? offsets[g * 4 + l] / 1200.f : 0.f;
				float_4 pitch = freqParam + pitchIn + detune;
				float_4 freq;
				if (!linear) {
					pitch += fmIn * fmParam;
					freq = dsp::FREQ_C4 * dsp::approxExp2_taylor5(pitch + 30.f) / std::pow(2.f, 30.f);
				}
				else {
					// Through-zero, deviation proportional to the carrier (see linearFm)
					freq = dsp::FREQ_C4 * dsp::approxExp2_taylor5(pitch + 30.f) / std::pow(2.f, 30.f);
					freq = jxmp::linearFm(freq, float_4(fmIn * fmParam));
				}
				o.freq = simd::clamp(freq, -args.sampleRate / 2.f, args.sampleRate / 2.f);
				o.setPulseWidth(float_4(pw));
				o.syncEnabled = inputs[SYNC_INPUT].isConnected();
				o.process(args.sampleTime, sync);

				const float_4 s = o.sin(), t = o.tri(), w = o.saw(), q = o.sqr();
				for (int l = 0; l < lanes; ++l) {
					sum[0] += s[l];
					sum[1] += t[l];
					sum[2] += w[l];
					sum[3] += q[l];
				}
			}

			// The sub follows the least detuned voice (the middle one for an odd count), so it stays in tune
			int centre = 0;
			for (int k = 1; k < voices; ++k)
				if (std::fabs(offsets[k]) < std::fabs(offsets[centre]))
					centre = k;
			const float subV = sub[c].process(osc[c][centre / 4].phase[centre % 4], subOct);
			const float morph = params[MORPH_PARAM].getValue() + inputs[MORPH_INPUT].getPolyVoltage(c) / 10.f * 3.f * params[MORPH_CV_PARAM].getValue();
			float out[6];
			for (int i = 0; i < 4; ++i)
				out[i] = 5.f * sum[i] * norm;
			out[4] = 5.f * subV;
			out[5] = jxmp::morph(out[0], out[1], out[2], out[3], morph) + subLevel * out[4];

			bool finite = true;
			for (int i = 0; i < 6; ++i) {
				finite = finite && std::isfinite(out[i]);
				outputs[SIN_OUTPUT + i].setVoltage(math::clamp(out[i], -12.f, 12.f), c);
			}
			if (!finite) {
				// Never let a bad state stick: restart this channel's oscillators
				osc[c][0] = Oscillator();
				osc[c][1] = Oscillator();
				fmCoupling[c] = jxmp::FmCoupling();
				for (int i = 0; i < 6; ++i)
					outputs[SIN_OUTPUT + i].setVoltage(0.f, c);
			}
		}
		for (int i = 0; i < NUM_OUTPUTS; ++i)
			outputs[i].setChannels(channels);
	}
};


struct OscWidget : JXMPModuleWidget {
	OscWidget(Osc* const module) {
		setup(module, "JX-OSC", nvgRGB(0xee, 0x7b, 0x1f), 18);

		// Front: JXMP style, three framed sections. Names above the knobs, scales in the parameters' real
		// values with numbers only at both ends and the centre (units are in the tooltips).
		namespace st = jxmp::style;
		styled();
		const float nameSize = 7.5f;

		// PITCH
		section(4.f, 20.5f, 83.44f, 33.f, "PITCH");
		const float pName = 25.f, pRow = 41.5f;
		std::vector<st::Mark> freqMarks;
		for (int o = 0; o <= 8; ++o)
			freqMarks.push_back({-48.f + 12.f * o, o == 0 ? "16" : o == 4 ? "262" : o == 8 ? "4k" : ""});
		label(math::Vec(18.f, pName), "FREQ", nameSize);
		knob(math::Vec(18.f, pRow), Osc::FREQ_PARAM, 15.f, st::CAP_MAIN, -54.f, 54.f, freqMarks);
		label(math::Vec(40.f, pName), "OCTAVE", nameSize);
		knob(math::Vec(40.f, pRow), Osc::OCTAVE_PARAM, 9.f, st::CAP_BLACK, -2.f, 2.f,
		     {{-2.f, "-2"}, {-1.f, ""}, {0.f, "0"}, {1.f, ""}, {2.f, "+2"}});
		label(math::Vec(56.f, pName), "FM", nameSize);
		knob(math::Vec(56.f, pRow), Osc::FM_PARAM, 7.f, st::CAP_GREY, -1.f, 1.f, st::bipolar());
		label(math::Vec(68.f, pName), "FM MODE", nameSize);
		toggle(math::Vec(68.f, pRow), Osc::LINEAR_PARAM, 2, {"LIN", "EXP"});
		label(math::Vec(79.f, pName), "SYNC", nameSize);
		toggle(math::Vec(79.f, pRow), Osc::SYNC_PARAM, 2, {"HARD", "SOFT"});

		// SHAPE
		section(4.f, 57.f, 83.44f, 31.f, "SHAPE");
		const float sName = 62.f, sRow = 76.f;
		label(math::Vec(16.f, sName), "PW", nameSize);
		knob(math::Vec(16.f, sRow), Osc::PW_PARAM, 9.f, st::CAP_WHITE, 0.01f, 0.99f,
		     {{0.01f, "1"}, {0.1f, ""}, {0.2f, ""}, {0.3f, ""}, {0.4f, ""}, {0.5f, "50"}, {0.6f, ""}, {0.7f, ""}, {0.8f, ""}, {0.9f, ""}, {0.99f, "99"}});
		label(math::Vec(32.f, sName), "PWM", nameSize);
		knob(math::Vec(32.f, sRow), Osc::PW_CV_PARAM, 7.f, st::CAP_GREY, -1.f, 1.f, st::bipolar());
		const math::Vec morphPos(53.f, sRow);
		label(math::Vec(53.f, sName), "MORPH", nameSize);
		knob(morphPos, Osc::MORPH_PARAM, 10.f, st::CAP_MAIN, 0.f, 3.f, {{0.f, ""}, {1.f, ""}, {2.f, ""}, {3.f, ""}});
		const st::Icon waves[4] = {st::ICON_SIN, st::ICON_TRI, st::ICON_SAW, st::ICON_SQR};
		for (int w = 0; w < 4; ++w) {
			const float a = -0.83f * M_PI + 1.66f * M_PI * w / 3.f - M_PI / 2;
			icon(waves[w], morphPos.plus(math::Vec(std::cos(a), std::sin(a)).mult(9.f)), 3.2f);
		}
		label(math::Vec(75.f, sName), "MORPH CV", nameSize);
		knob(math::Vec(75.f, sRow), Osc::MORPH_CV_PARAM, 7.f, st::CAP_GREY, -1.f, 1.f, st::bipolar());

		// UNISON · SUB
		section(4.f, 91.5f, 83.44f, 26.f, "UNISON · SUB");
		const float uName = 96.5f, uRow = 109.f;
		label(math::Vec(16.f, uName), "VOICES", nameSize);
		knob(math::Vec(16.f, uRow), Osc::VOICES_PARAM, 9.f, st::CAP_BLACK, 1.f, 7.f,
		     {{1.f, "1"}, {2.f, ""}, {3.f, ""}, {4.f, "4"}, {5.f, ""}, {6.f, ""}, {7.f, "7"}});
		label(math::Vec(35.f, uName), "DETUNE", nameSize);
		knob(math::Vec(35.f, uRow), Osc::DETUNE_PARAM, 9.f, st::CAP_WHITE, 0.f, 50.f,
		     st::marks(0.f, 50.f, 5.f, 5, [](float v) { return string::f("%d", (int) v); }));
		label(math::Vec(54.f, uName), "SUB LEVEL", nameSize);
		knob(math::Vec(54.f, uRow), Osc::SUB_LEVEL_PARAM, 9.f, st::CAP_WHITE, 0.f, 1.f,
		     st::marks(0.f, 1.f, 0.1f, 5, [](float v) { return string::f("%d", (int) std::round(v * 100.f)); }));
		label(math::Vec(72.f, uName), "SUB OCT", nameSize);
		toggle(math::Vec(72.f, uRow), Osc::SUB_OCT_PARAM, 2, {"-2", "-1"});

		// Back: sockets
		for (int i = 0; i < Osc::NUM_INPUTS; ++i)
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(16.f, 32.f + i * 15.f)), module, Osc::PITCH_INPUT + i));
		for (int i = 0; i < 4; ++i)
			addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(50.f, 32.f + i * 15.f)), module, Osc::SIN_OUTPUT + i));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(72.f, 32.f)), module, Osc::SUB_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(72.f, 47.f)), module, Osc::MIX_OUTPUT));
	}
};

} // namespace


Model* modelJXMPVCO = createModel<Osc, OscWidget>("VCO");
