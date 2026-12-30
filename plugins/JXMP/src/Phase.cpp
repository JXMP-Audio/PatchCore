/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-PHASE: phaser with four or eight stages and flanger, stereo.
 */

#include "GridWidget.hpp"
#include "dsp/Phaser.hpp"

#include <complex>

namespace {

namespace ph = jxmp::phase;
const NVGcolor kTeal = nvgRGB(0x3f, 0xc8, 0xa4);

struct Phase : engine::Module {
	enum ParamIds { RATE_PARAM, DEPTH_PARAM, CENTRE_PARAM, FEEDBACK_PARAM, SPREAD_PARAM, MIX_PARAM, MODE_PARAM, NUM_PARAMS };
	enum InputIds { IN_L_INPUT, IN_R_INPUT, RATE_INPUT, DEPTH_INPUT, CENTRE_INPUT, NUM_INPUTS };
	enum OutputIds { OUT_L_OUTPUT, OUT_R_OUTPUT, NUM_OUTPUTS };
	enum LightIds { NUM_LIGHTS };

	ph::Phaser phaser;
	ph::Settings set;

	Phase() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(RATE_PARAM, 0.f, 1.f, 0.4f, "Rate", " Hz", 200.f, 0.03f)->description = "How fast it sweeps, 0.03 to 6 Hz.";
		configParam(DEPTH_PARAM, 0.f, 1.f, 0.6f, "Depth", "%", 0.f, 100.f)->description = "How far it sweeps. 0 = it stands still where CENTER is.";
		configParam(CENTRE_PARAM, 0.f, 1.f, 0.5f, "Center", "%", 0.f, 100.f)->description = "Where it sweeps: low and dark to high and glassy.";
		configParam(FEEDBACK_PARAM, -1.f, 1.f, 0.3f, "Feedback", "%", 0.f, 100.f)->description = "Sharpens the effect. To the left it is hollow, to the right it rings.";
		configParam(SPREAD_PARAM, 0.f, 1.f, 0.5f, "Stereo", "%", 0.f, 100.f)->description = "The right side sweeps behind the left one. 100 % = the opposite way.";
		configParam(MIX_PARAM, 0.f, 1.f, 0.5f, "Mix", "%", 0.f, 100.f)->description = "The effect is deepest at 50 %.";
		configSwitch(MODE_PARAM, 0.f, 2.f, 2.f, "Mode", {"Flanger", "Phaser, 8 stages", "Phaser, 4 stages"})->description = "4 stages: soft and classic. 8 stages: richer. Flanger: the jet plane.";
		configInput(IN_L_INPUT, "In L")->description = "Left, or mono.";
		configInput(IN_R_INPUT, "In R")->description = "Empty = the same as IN L.";
		configInput(RATE_INPUT, "Rate CV")->description = "Adds to RATE, 10 % per volt.";
		configInput(DEPTH_INPUT, "Depth CV")->description = "Adds to DEPTH, 10 % per volt.";
		configInput(CENTRE_INPUT, "Center CV")->description = "Adds to CENTER, 10 % per volt. With DEPTH at 0 the CV does the sweeping.";
		configOutput(OUT_L_OUTPUT, "Out L")->description = "Left side of the result.";
		configOutput(OUT_R_OUTPUT, "Out R")->description = "Right side of the result.";
		configBypass(IN_L_INPUT, OUT_L_OUTPUT);
		configBypass(IN_R_INPUT, OUT_R_OUTPUT);
		slow.setDivision(8);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override { phaser.setSampleRate(e.sampleRate); }

	void process(const ProcessArgs& args) override {
		phaser.setSampleRate(args.sampleRate);
		if (slow.process()) {
			auto knob = [&](int param, int input) { return math::clamp(params[param].getValue() + inputs[input].getVoltage() / 10.f, 0.f, 1.f); };
			set.mode = (ph::Mode) math::clamp((int) std::round(params[MODE_PARAM].getValue()), 0, 2);
			set.rate = 0.03f * std::pow(200.f, knob(RATE_PARAM, RATE_INPUT));
			set.depth = knob(DEPTH_PARAM, DEPTH_INPUT);
			set.centre = knob(CENTRE_PARAM, CENTRE_INPUT);
			set.feedback = params[FEEDBACK_PARAM].getValue();
			set.spread = params[SPREAD_PARAM].getValue();
			set.mix = params[MIX_PARAM].getValue();
		}
		const float inL = inputs[IN_L_INPUT].getVoltageSum(), inR = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltageSum() : inL;
		float l, r;
		phaser.process(inL, inR, set, &l, &r);
		outputs[OUT_L_OUTPUT].setVoltage(math::clamp(l, -12.f, 12.f));
		outputs[OUT_R_OUTPUT].setVoltage(math::clamp(r, -12.f, 12.f));
	}

private:
	dsp::ClockDivider slow;
};

/** What the effect does to every frequency right now, left bright, right dim: the notches travel */
struct PhaseWindow : JXMPWindow {
	Phase* module = nullptr;

	PhaseWindow() { color = kTeal; }
	static float gain(const ph::Settings& s, float place, float hz) {
		typedef std::complex<float> C;
		const float fs = 48000.f, w = 2.f * float(M_PI) * hz / fs, back = math::clamp(s.feedback, -0.93f, 0.93f);
		const C z = std::polar(1.f, -w);  // the way back takes one sample more
		C path;
		if (s.mode == ph::FLANGER) {
			path = std::polar(1.f, -2.f * float(M_PI) * hz * place * 0.001f);
		}
		else {
			const float t = std::tan(float(M_PI) * std::min(place, 19000.f) / fs), a = (t - 1.f) / (t + 1.f);
			const C one = (a + z) / (1.f + a * z);
			path = C(1.f, 0.f);
			for (int k = 0; k < (s.mode == ph::PHASER8 ? 8 : 4); ++k)
				path *= one;
		}
		const C wet = path / (1.f - back * path * z);
		return std::abs(std::cos(s.mix * float(M_PI) / 2) + std::sin(s.mix * float(M_PI) / 2) * wet);
	}
	void lit(NVGcontext* vg) override {
		const NVGcolor on = jxmp::style::vfdTint(kTeal);
		const ph::Settings set = module ? module->set : ph::Settings();
		const float x0 = mm2px(2.2f), x1 = box.size.x - x0, h = box.size.y;
		for (int c = 1; c >= 0; --c) {
			const float place = module ? module->phaser.place[c] : (c ? 1500.f : 700.f);
			// The notches of the flanger get closer than the window can show: every point is the mean over its place,
			// so they fade into a line there
			const int points = 300, mean = set.mode == ph::FLANGER ? 8 : 1;
			float x[points + 1], y[points + 1];
			for (int i = 0; i <= points; ++i) {
				float sum = 0.f;
				for (int k = 0; k < mean; ++k) {
					const float at = i + (mean > 1 ? 4.f * ((k + 0.5f) / mean - 0.5f) : 0.f);
					sum += 20.f * std::log10(std::max(gain(set, place, 50.f * std::pow(320.f, at / points)), 1e-3f));
				}
				x[i] = x0 + (x1 - x0) * i / points;
				y[i] = math::clamp(h * 0.36f - sum / mean * h * 0.024f, h * 0.08f, h * 0.94f);
			}
			// Two paths: NanoVG keeps the shape it stroked, points added after that are not in the fill
			for (int fill = c ? 0 : 1; fill >= 0; --fill) {
				nvgBeginPath(vg);
				for (int i = 0; i <= points; ++i)
					i ? nvgLineTo(vg, x[i], y[i]) : nvgMoveTo(vg, x[i], y[i]);
				if (fill) {
					nvgLineTo(vg, x1, h);
					nvgLineTo(vg, x0, h);
					nvgClosePath(vg);
					nvgFillColor(vg, color::alpha(on, 0.12f));
					nvgFill(vg);
					continue;
				}
				nvgLineJoin(vg, NVG_ROUND);
				nvgStrokeWidth(vg, c ? 1.f : 1.6f);
				nvgStrokeColor(vg, color::alpha(on, c ? 0.4f : 1.f));
				nvgStroke(vg);
			}
		}
	}
};

struct PhaseWidget : JXMPGridWidget {
	PhaseWidget(Phase* const module) {
		grid(module, "JX-PHASE", kTeal, "SWEEP", "SOUND", "MODE");
		window<PhaseWindow>(module);
		cell(0, 0, "RATE", Phase::RATE_PARAM, 0.f, 1.f, ends(".03", "6Hz"));
		cell(0, 1, "DEPTH", Phase::DEPTH_PARAM, 0.f, 1.f, percent());
		cell(0, 2, "CENTER", Phase::CENTRE_PARAM, 0.f, 1.f, ends("LOW", "HIGH"));
		cell(1, 0, "FEEDBACK", Phase::FEEDBACK_PARAM, -1.f, 1.f, {{-1.f, "-"}, {-0.5f, ""}, {0.f, ""}, {0.5f, ""}, {1.f, "+"}});
		cell(1, 1, "STEREO", Phase::SPREAD_PARAM, 0.f, 1.f, percent());
		cell(1, 2, "MIX", Phase::MIX_PARAM, 0.f, 1.f, ends("DRY", "WET"));
		const math::Vec at(30.f, 108.f);
		toggle(at, Phase::MODE_PARAM, 3, {});
		ledLegends(at, 3, {"PHASER 4", "PHASER 8", "FLANGER"}, 6.f);
		sockets(module, {Phase::IN_L_INPUT, Phase::IN_R_INPUT}, {Phase::RATE_INPUT, Phase::DEPTH_INPUT, Phase::CENTRE_INPUT}, {Phase::OUT_L_OUTPUT, Phase::OUT_R_OUTPUT});
	}
};

} // namespace

Model* modelJXMPPhaser = createModel<Phase, PhaseWidget>("Phaser");
