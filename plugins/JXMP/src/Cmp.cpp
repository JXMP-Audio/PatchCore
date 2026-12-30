/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-CMP: stereo compressor with a needle that shows what it takes away. A cable in SIDECHAIN makes another sound
 * (a kick) decide when to turn this one down.
 */

#include "JXMPWidget.hpp"
#include "dsp/Compressor.hpp"

#include <atomic>

namespace {

struct Cmp : engine::Module {
	enum ParamIds { THRESHOLD_PARAM, RATIO_PARAM, MAKEUP_PARAM, ATTACK_PARAM, RELEASE_PARAM, MIX_PARAM, LOWCUT_PARAM, LISTEN_PARAM, NUM_PARAMS };
	enum InputIds { IN_L_INPUT, IN_R_INPUT, SIDECHAIN_INPUT, THRESHOLD_INPUT, RATIO_INPUT, MAKEUP_INPUT, NUM_INPUTS };
	enum OutputIds { OUT_L_OUTPUT, OUT_R_OUTPUT, GR_OUTPUT, NUM_OUTPUTS };
	enum LightIds { LISTEN_LIGHT, NUM_LIGHTS };

	jxmp::Compressor compressor;
	jxmp::Compressor::Settings settings;
	/** dB, for the needle */
	std::atomic<float> showReduction{0.f};

	Cmp() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(THRESHOLD_PARAM, -40.f, 0.f, -18.f, "Threshold", " dB")->description = "Louder than this gets turned down. 0 dB = a peak of 5 V.";
		configParam(RATIO_PARAM, 0.f, 1.f, 0.4628f, "Ratio", " : 1", 20.f, 1.f)->description = "How much: at 4 : 1, 4 dB too loud become 1 dB. 1 = nothing, 20 = a wall.";
		configParam(MAKEUP_PARAM, 0.f, 24.f, 0.f, "Makeup", " dB")->description = "Brings the level back up after the compression.";
		configParam(ATTACK_PARAM, 0.f, 1.f, 0.5663f, "Attack", " ms", 1000.f, 0.1f)->description = "How fast it turns down. Slow lets the start of a hit through: punch.";
		configParam(RELEASE_PARAM, 0.f, 1.f, 0.5111f, "Release", " ms", 200.f, 10.f)->description = "How fast it comes back up.";
		configParam(MIX_PARAM, 0.f, 1.f, 1.f, "Mix", "%", 0.f, 100.f)->description = "Untouched to compressed; between them is parallel compression.";
		configParam(LOWCUT_PARAM, 0.f, 1.f, 0.f, "Low cut", " Hz", 25.f, 20.f)->description = "Makes the compressor deaf to deep notes, so a bass does not pump the rest. The sound itself is not cut. Fully left = off.";
		configSwitch(LISTEN_PARAM, 0.f, 1.f, 0.f, "Listen", {"Off", "The sidechain"})->description = "Hear what the compressor listens to.";
		configInput(IN_L_INPUT, "In L")->description = "Left (or mono) input. A polyphonic cable is summed.";
		configInput(IN_R_INPUT, "In R")->description = "Right input; unpatched, the left input is used.";
		configInput(SIDECHAIN_INPUT, "Sidechain")->description = "The sound that decides, for example a kick. Unpatched, the compressor listens to its own input.";
		configInput(THRESHOLD_INPUT, "Thresh CV")->description = "Adds to THRESHOLD, 4 dB per volt.";
		configInput(RATIO_INPUT, "Ratio CV")->description = "Adds to RATIO, 10 % of the knob per volt.";
		configInput(MAKEUP_INPUT, "Makeup CV")->description = "Adds to MAKEUP, 2.4 dB per volt.";
		configOutput(OUT_L_OUTPUT, "Out L")->description = "Left output, 1.5 ms late.";
		configOutput(OUT_R_OUTPUT, "Out R")->description = "Right output, 1.5 ms late.";
		configOutput(GR_OUTPUT, "GR CV")->description = "What is taken away: 0..10 V for 0..20 dB.";
		configBypass(IN_L_INPUT, OUT_L_OUTPUT);
		configBypass(IN_R_INPUT, OUT_R_OUTPUT);
		compressor.setSampleRate(48000.f);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		compressor.setSampleRate(e.sampleRate);
	}

	/** Reads knob and socket; the pow only when something moved */
	void update(float& seen, float& value, int param, int input, float base, float multiplier) {
		const float k = math::clamp(params[param].getValue() + (input >= 0 ? inputs[input].getVoltage() / 10.f : 0.f), 0.f, 1.f);
		if (k == seen)
			return;
		seen = k;
		value = multiplier * std::pow(base, k);
	}

	void process(const ProcessArgs& args) override {
		settings.threshold = math::clamp(params[THRESHOLD_PARAM].getValue() + inputs[THRESHOLD_INPUT].getVoltage() * 4.f, -40.f, 0.f);
		settings.makeup = math::clamp(params[MAKEUP_PARAM].getValue() + inputs[MAKEUP_INPUT].getVoltage() * 2.4f, 0.f, 24.f);
		update(seen[0], settings.ratio, RATIO_PARAM, RATIO_INPUT, 20.f, 1.f);
		update(seen[1], settings.attack, ATTACK_PARAM, -1, 1000.f, 0.0001f);
		update(seen[2], settings.release, RELEASE_PARAM, -1, 200.f, 0.01f);
		update(seen[3], settings.lowCut, LOWCUT_PARAM, -1, 25.f, 20.f);
		settings.mix = params[MIX_PARAM].getValue();
		settings.listen = params[LISTEN_PARAM].getValue() > 0.5f;

		const float inL = inputs[IN_L_INPUT].getVoltageSum();
		const float inR = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltageSum() : inL;
		const bool side = inputs[SIDECHAIN_INPUT].isConnected();
		const float key = side ? inputs[SIDECHAIN_INPUT].getVoltageSum() : 0.f;
		float l, r;
		compressor.process(inL, inR, side ? key : inL, side ? key : inR, settings, &l, &r);
		outputs[OUT_L_OUTPUT].setVoltage(l);
		outputs[OUT_R_OUTPUT].setVoltage(r);
		outputs[GR_OUTPUT].setVoltage(math::clamp(compressor.reduction * 0.5f, 0.f, 10.f));
		showReduction = compressor.reduction;
		lights[LISTEN_LIGHT].setBrightness(settings.listen ? 1.f : 0.f);
	}

private:
	float seen[4] = {-1.f, -1.f, -1.f, -1.f};
};

/** Cream meter like those of JX-CONSOLE; the needle rests at 0 on the right and falls to the left */
struct ReductionMeter : widget::TransparentWidget {
	Cmp* module = nullptr;
	float shown = 0.f;

	/** 0 dB = 1 (right), 20 dB = 0: more room for the first few dB */
	static float place(float db) {
		return 1.f - std::pow(math::clamp(db, 0.f, 22.f) / 20.f, 0.62f);
	}

	void step() override {
		if (module)
			shown += (module->showReduction.load() - shown) * 0.45f;
		TransparentWidget::step();
	}

	void draw(const DrawArgs& args) override {
		namespace st = jxmp::style;
		NVGcontext* const vg = args.vg;
		const float w = box.size.x, h = box.size.y, b = 3.f;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, w, h, 3.f);
		nvgFillColor(vg, nvgRGB(0x0e, 0x0e, 0x10));
		nvgFill(vg);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, b, b, w - 2 * b, h - 2 * b, 2.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, 0, b, 0, h - b, nvgRGB(0xf6, 0xea, 0xc6), nvgRGB(0xe0, 0xcb, 0x95)));
		nvgFill(vg);
		nvgFillPaint(vg, nvgRadialGradient(vg, w / 2, h * 0.95f, h * 0.1f, h * 1.1f, nvgRGBAf(1.f, 0.86f, 0.45f, 0.35f), nvgRGBAf(1.f, 0.86f, 0.45f, 0.f)));
		nvgFill(vg);

		const math::Vec pivot(w / 2, h * 1.45f);
		const float radius = h * 1.02f;
		const NVGcolor ink = nvgRGB(0x2a, 0x24, 0x1c);
		auto at = [&](float t, float r) {
			const float a = -0.84f + 1.68f * t - float(M_PI) / 2;
			return math::Vec(pivot.x + std::cos(a) * r, pivot.y + std::sin(a) * r);
		};
		auto line = [&](math::Vec p, math::Vec q, float width, NVGcolor color) {
			nvgBeginPath(vg);
			nvgMoveTo(vg, p.x, p.y);
			nvgLineTo(vg, q.x, q.y);
			nvgStrokeWidth(vg, width);
			nvgStrokeColor(vg, color);
			nvgStroke(vg);
		};
		nvgSave(vg);
		nvgScissor(vg, b, b, w - 2 * b, h - 2 * b);
		nvgBeginPath(vg);
		nvgArc(vg, pivot.x, pivot.y, radius, -0.84f - float(M_PI) / 2, 0.84f - float(M_PI) / 2, NVG_CW);
		nvgStrokeWidth(vg, 0.8f);
		nvgStrokeColor(vg, ink);
		nvgStroke(vg);
		for (const int m : {0, 1, 2, 3, 5, 7, 10, 15, 20}) {
			const bool named = m != 2 && m != 7 && m != 15;
			const float t = place(m);
			line(at(t, radius), at(t, radius + (named ? 6.f : 3.5f)), named ? 1.f : 0.7f, ink);
			if (named)
				st::text(vg, at(t, radius + 12.f), string::f("%d", m), 8.5f, ink, st::FONT_NUMBER, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.f);
		}
		st::text(vg, math::Vec(w / 2, h * 0.72f), "dB", 11.f, ink, st::FONT_TITLE, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.4f);
		const float t = place(module ? shown : 5.f);
		const math::Vec p = at(t, h * 0.4f), q = at(t, radius + 4.f);
		line(p.plus(math::Vec(1.f, 1.4f)), q.plus(math::Vec(1.f, 1.4f)), 1.4f, nvgRGBAf(0, 0, 0, 0.18f));
		line(p, q, 1.3f, nvgRGB(0x12, 0x12, 0x12));
		nvgRestore(vg);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, b, b, w - 2 * b, (h - 2 * b) * 0.45f, 2.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, 0, b, 0, b + h * 0.45f, nvgRGBAf(1, 1, 1, 0.22f), nvgRGBAf(1, 1, 1, 0.f)));
		nvgFill(vg);
	}
};

struct CmpWidget : JXMPModuleWidget {
	CmpWidget(Cmp* const module) {
		namespace st = jxmp::style;
		setup(module, "JX-CMP", nvgRGB(0xa8, 0xc4, 0xa0), 14);
		styled();
		const float xs[3] = {15.f, 35.56f, 56.1f}, size = 7.5f;

		section(4.f, 20.5f, 63.12f, 31.f, "GAIN REDUCTION");
		ReductionMeter* const meter = new ReductionMeter;
		meter->module = module;
		meter->box = math::Rect(mm2px(math::Vec(7.5f, 24.f)), mm2px(math::Vec(56.1f, 25.f)));
		addChild(meter);

		section(4.f, 53.5f, 63.12f, 24.f, "COMPRESS");
		label(math::Vec(xs[0], 57.5f), "THRESHOLD", size);
		knob(math::Vec(xs[0], 68.5f), Cmp::THRESHOLD_PARAM, 12.f, st::CAP_MAIN, -40.f, 0.f, {{-40.f, "-40"}, {-30.f, ""}, {-20.f, ""}, {-10.f, ""}, {0.f, "0"}});
		label(math::Vec(xs[1], 57.5f), "RATIO", size);
		knob(math::Vec(xs[1], 68.5f), Cmp::RATIO_PARAM, 9.f, st::CAP_WHITE, 0.f, 1.f, {{0.f, "1"}, {0.231f, ""}, {0.4628f, "4"}, {0.694f, ""}, {1.f, "20"}});
		label(math::Vec(xs[2], 57.5f), "MAKEUP", size);
		knob(math::Vec(xs[2], 68.5f), Cmp::MAKEUP_PARAM, 9.f, st::CAP_WHITE, 0.f, 24.f, {{0.f, "0"}, {6.f, ""}, {12.f, "12"}, {18.f, ""}, {24.f, "24"}});

		section(4.f, 79.5f, 63.12f, 20.f, "TIME · MIX");
		label(math::Vec(xs[0], 83.5f), "ATTACK", size);
		knob(math::Vec(xs[0], 92.f), Cmp::ATTACK_PARAM, 8.f, st::CAP_WHITE, 0.f, 1.f, {{0.f, ".1"}, {0.333f, ""}, {0.667f, ""}, {1.f, "100"}});
		label(math::Vec(xs[1], 83.5f), "RELEASE", size);
		knob(math::Vec(xs[1], 92.f), Cmp::RELEASE_PARAM, 8.f, st::CAP_WHITE, 0.f, 1.f, {{0.f, "10"}, {0.4346f, ""}, {0.869f, ""}, {1.f, "2s"}});
		label(math::Vec(xs[2], 83.5f), "MIX", size);
		knob(math::Vec(xs[2], 92.f), Cmp::MIX_PARAM, 8.f, st::CAP_WHITE, 0.f, 1.f, {{0.f, "DRY"}, {0.25f, ""}, {0.5f, ""}, {0.75f, ""}, {1.f, "100"}});

		section(4.f, 101.5f, 63.12f, 16.5f, "SIDECHAIN");
		label(math::Vec(24.f, 104.7f), "LOW CUT", size);
		knob(math::Vec(24.f, 111.5f), Cmp::LOWCUT_PARAM, 7.f, st::CAP_GREY, 0.f, 1.f, {{0.f, "OFF"}, {0.5f, ""}, {1.f, "500"}});
		label(math::Vec(47.f, 104.7f), "LISTEN", size);
		addParam(createLightParamCentered<VCVLightBezelLatch<GreenLight>>(mm2px(math::Vec(47.f, 111.5f)), module, Cmp::LISTEN_PARAM, Cmp::LISTEN_LIGHT));

		// Back: sockets
		for (int i = 0; i < 3; ++i) {
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(14.f, 38.f + i * 22.f)), module, Cmp::IN_L_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(35.f, 38.f + i * 22.f)), module, Cmp::THRESHOLD_INPUT + i));
			addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(57.f, 38.f + i * 22.f)), module, Cmp::OUT_L_OUTPUT + i));
		}
	}
};

} // namespace

Model* modelJXMPCompressor = createModel<Cmp, CmpWidget>("Compressor");
