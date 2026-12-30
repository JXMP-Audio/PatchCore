/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-TAPE: an old tape machine: warm drive, swaying speed, worn top end, hiss, and a STOP button that brings the sound
 * down to a standstill.
 */

#include "GridWidget.hpp"
#include "dsp/Tape.hpp"

namespace {

const NVGcolor kRust = nvgRGB(0xd0, 0x7a, 0x42);

struct Tape : engine::Module {
	enum ParamIds { DRIVE_PARAM, WOW_PARAM, FLUTTER_PARAM, AGE_PARAM, HISS_PARAM, LEVEL_PARAM, STOP_TIME_PARAM, START_TIME_PARAM, STOP_PARAM, NUM_PARAMS };
	enum InputIds { IN_L_INPUT, IN_R_INPUT, STOP_INPUT, DRIVE_INPUT, WOW_INPUT, AGE_INPUT, NUM_INPUTS };
	enum OutputIds { OUT_L_OUTPUT, OUT_R_OUTPUT, NUM_OUTPUTS };
	enum LightIds { STOP_LIGHT, NUM_LIGHTS };

	jxmp::tape::Machine machine;
	/** For the window */
	float turn = 0.f, meter = 0.f;

	Tape() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(DRIVE_PARAM, 0.f, 1.f, 0.35f, "Drive", "%", 0.f, 100.f)->description = "How hot it is recorded: warm in the middle, thick and squashed at the top.";
		configParam(WOW_PARAM, 0.f, 1.f, 0.25f, "Wow", "%", 0.f, 100.f)->description = "Slow swaying of the pitch, like a worn cassette.";
		configParam(FLUTTER_PARAM, 0.f, 1.f, 0.2f, "Flutter", "%", 0.f, 100.f)->description = "Fast trembling of the pitch.";
		configParam(AGE_PARAM, 0.f, 1.f, 0.3f, "Age", "%", 0.f, 100.f)->description = "Wears off the high end and thickens the bass.";
		configParam(HISS_PARAM, 0.f, 1.f, 0.f, "Hiss", "%", 0.f, 100.f)->description = "The noise of the tape.";
		configParam(LEVEL_PARAM, 0.f, 1.5f, 1.f, "Level", "%", 0.f, 100.f);
		configParam(STOP_TIME_PARAM, 0.f, 1.f, 0.55f, "Stop time", " s", 40.f, 0.1f)->description = "How long the tape takes to stand still, 0.1 to 4 s.";
		configParam(START_TIME_PARAM, 0.f, 1.f, 0.35f, "Start time", " s", 40.f, 0.05f)->description = "How long it takes to wind up again, 0.05 to 2 s.";
		configSwitch(STOP_PARAM, 0.f, 1.f, 0.f, "Stop", {"Running", "Stopped"})->description = "Stops the motor: the sound slows down to nothing. Press again and it winds up.";
		configInput(IN_L_INPUT, "In L")->description = "Left, or mono.";
		configInput(IN_R_INPUT, "In R")->description = "Empty = the same as IN L.";
		configInput(STOP_INPUT, "Stop")->description = "A gate stops the tape while it is high.";
		configInput(DRIVE_INPUT, "Drive CV")->description = "Adds to DRIVE, 10 % per volt.";
		configInput(WOW_INPUT, "Wow CV")->description = "Adds to WOW, 10 % per volt.";
		configInput(AGE_INPUT, "Age CV")->description = "Adds to AGE, 10 % per volt.";
		configOutput(OUT_L_OUTPUT, "Out L")->description = "Left side of the result.";
		configOutput(OUT_R_OUTPUT, "Out R")->description = "Right side of the result.";
		configBypass(IN_L_INPUT, OUT_L_OUTPUT);
		configBypass(IN_R_INPUT, OUT_R_OUTPUT);
		slow.setDivision(16);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override { machine.setSampleRate(e.sampleRate); }

	void process(const ProcessArgs& args) override {
		machine.setSampleRate(args.sampleRate);
		if (slow.process()) {
			auto knob = [&](int param, int input) { return math::clamp(params[param].getValue() + inputs[input].getVoltage() / 10.f, 0.f, 1.f); };
			set.drive = knob(DRIVE_PARAM, DRIVE_INPUT);
			set.wow = knob(WOW_PARAM, WOW_INPUT);
			set.flutter = params[FLUTTER_PARAM].getValue();
			set.age = knob(AGE_PARAM, AGE_INPUT);
			set.hiss = params[HISS_PARAM].getValue();
			set.stop = params[STOP_PARAM].getValue() > 0.5f || inputs[STOP_INPUT].getVoltage() >= 1.f;
			set.stopTime = 0.1f * std::pow(40.f, params[STOP_TIME_PARAM].getValue());
			set.startTime = 0.05f * std::pow(40.f, params[START_TIME_PARAM].getValue());
			lights[STOP_LIGHT].setBrightness(set.stop);
			turn += machine.speed() * 16.f * args.sampleTime * 0.45f;
			turn -= std::floor(turn);
		}
		const float inL = inputs[IN_L_INPUT].getVoltageSum(), inR = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltageSum() : inL;
		float l, r;
		machine.process(inL, inR, set, &l, &r);
		level += (params[LEVEL_PARAM].getValue() - level) * std::min(1.f, 100.f * args.sampleTime);
		l = math::clamp(l * level, -12.f, 12.f);
		r = math::clamp(r * level, -12.f, 12.f);
		meter += (std::max(std::fabs(l), std::fabs(r)) * 0.2f - meter) * std::min(1.f, args.sampleTime * 7.f);
		outputs[OUT_L_OUTPUT].setVoltage(l);
		outputs[OUT_R_OUTPUT].setVoltage(r);
	}

private:
	jxmp::tape::Settings set;
	dsp::ClockDivider slow;
	float level = 1.f;
};

/** The way of the tape: off the left reel, over a small roller, past the head, over the other roller, onto the right
 * reel. Everything turns with the motor. Level between the reels */
struct TapeWindow : JXMPWindow {
	Tape* module = nullptr;

	TapeWindow() { color = kRust; }
	void lit(NVGcontext* vg) override {
		const NVGcolor on = jxmp::style::vfdTint(kRust);
		const float w = box.size.x, h = box.size.y, turn = module ? module->turn : 0.08f, level = module ? module->meter * 1.6f : 0.6f;
		const float speed = module ? module->machine.speed() : 1.f;
		auto fill = [&](float alpha) {
			nvgFillColor(vg, color::alpha(on, alpha));
			nvgFill(vg);
		};
		auto line = [&](float width, float alpha) {
			nvgStrokeWidth(vg, width);
			nvgStrokeColor(vg, color::alpha(on, alpha));
			nvgStroke(vg);
		};
		auto circle = [&](math::Vec c, float r) {
			nvgBeginPath(vg);
			nvgCircle(vg, c.x, c.y, r);
		};
		const math::Vec reel[2] = {{w * 0.33f, h * 0.42f}, {w * 0.67f, h * 0.42f}}, roller[2] = {{w * 0.11f, h * 0.79f}, {w * 0.89f, h * 0.79f}};
		const float pack[2] = {h * 0.33f, h * 0.25f}, small = h * 0.075f, low = roller[0].y + small;

		// The tape: from each reel to the outer side of its roller, and along the bottom
		math::Vec off[2], onto[2];
		for (int k = 0; k < 2; ++k) {
			const math::Vec d = roller[k].minus(reel[k]);
			const float side = k ? -1.f : 1.f, angle = std::atan2(d.y, d.x) + side * std::acos(math::clamp((pack[k] - small) / d.norm(), -1.f, 1.f));
			const math::Vec n(std::cos(angle), std::sin(angle));
			off[k] = reel[k].plus(n.mult(pack[k]));
			onto[k] = roller[k].plus(n.mult(small));
			nvgBeginPath(vg);
			nvgMoveTo(vg, off[k].x, off[k].y);
			nvgLineTo(vg, onto[k].x, onto[k].y);
			nvgArc(vg, roller[k].x, roller[k].y, small, angle, float(M_PI) / 2, k ? NVG_CW : NVG_CCW);
			nvgLineTo(vg, w / 2, low);
			line(1.3f, 0.9f);
		}
		// Marks on it run from left to right
		for (float x = roller[0].x + (turn * 6.f - std::floor(turn * 6.f)) * 9.f; x < roller[1].x; x += 9.f) {
			circle(math::Vec(x, low), 1.3f);
			fill(1.f);
		}
		for (int k = 0; k < 2; ++k) {
			// The wound tape, the hub with its teeth
			circle(reel[k], pack[k]);
			fill(0.14f);
			line(1.3f, 0.95f);
			for (float r = pack[k] - 2.2f; r > h * 0.15f; r -= 2.2f) {
				circle(reel[k], r);
				line(0.5f, 0.3f);
			}
			circle(reel[k], h * 0.12f);
			nvgFillColor(vg, nvgRGB(0x12, 0x09, 0x05));
			nvgFill(vg);
			line(1.2f, 1.f);
			nvgBeginPath(vg);
			for (int t = 0; t < 3; ++t) {
				const float a = 2.f * float(M_PI) * (t / 3.f - turn);
				const math::Vec d(std::cos(a), std::sin(a));
				nvgMoveTo(vg, reel[k].x + d.x * h * 0.035f, reel[k].y + d.y * h * 0.035f);
				nvgLineTo(vg, reel[k].x + d.x * h * 0.12f, reel[k].y + d.y * h * 0.12f);
			}
			line(1.6f, 1.f);
			// The small roller turns faster
			circle(roller[k], small - 1.f);
			fill(0.35f);
			const float a = 2.f * float(M_PI) * -turn * 3.f;
			nvgBeginPath(vg);
			nvgMoveTo(vg, roller[k].x, roller[k].y);
			nvgLineTo(vg, roller[k].x + std::cos(a) * (small - 1.2f), roller[k].y + std::sin(a) * (small - 1.2f));
			line(1.1f, 1.f);
		}
		// The head
		nvgBeginPath(vg);
		nvgRoundedRect(vg, w * 0.515f - 5.f, low - 10.f, 10.f, 5.5f, 1.2f);  // under the meter, clear of the marks
		fill(0.9f);
		for (int k = 0; k < 7; ++k) {
			nvgBeginPath(vg);
			nvgRect(vg, w * 0.515f - 4.f, h * 0.66f - (k + 1) * h * 0.075f, 8.f, h * 0.075f - 1.4f);
			nvgFillColor(vg, color::alpha(k > 4 ? nvgRGB(0xff, 0x5a, 0x4a) : on, level > (k + 0.5f) / 7.f ? 1.f : 0.13f));
			nvgFill(vg);
		}
		jxmp::style::vfdText(vg, math::Vec(mm2px(2.2f), h * 0.17f), speed >= 1.f ? "PLAY" : speed <= 0.f ? "STOP" : string::f("%d%%", (int) (speed * 100.f)), 7.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, on);
	}
};

struct TapeWidget : JXMPGridWidget {
	TapeWidget(Tape* const module) {
		grid(module, "JX-TAPE", kRust, "TAPE", "SOUND", "MOTOR");
		window<TapeWindow>(module);
		cell(0, 0, "DRIVE", Tape::DRIVE_PARAM, 0.f, 1.f, percent());
		cell(0, 1, "WOW", Tape::WOW_PARAM, 0.f, 1.f, percent());
		cell(0, 2, "FLUTTER", Tape::FLUTTER_PARAM, 0.f, 1.f, percent());
		cell(1, 0, "AGE", Tape::AGE_PARAM, 0.f, 1.f, ends("NEW", "OLD"));
		cell(1, 1, "HISS", Tape::HISS_PARAM, 0.f, 1.f, percent());
		cell(1, 2, "LEVEL", Tape::LEVEL_PARAM, 0.f, 1.5f, {{0.f, "0"}, {0.5f, ""}, {1.f, "100"}, {1.5f, "150"}});
		cell(2, 0, "STOP TIME", Tape::STOP_TIME_PARAM, 0.f, 1.f, ends(".1s", "4s"));
		cell(2, 1, "START TIME", Tape::START_TIME_PARAM, 0.f, 1.f, ends(".05", "2s"));
		name(2, 2, "STOP");
		addParam(createLightParamCentered<VCVLightBezelLatch<RedLight>>(mm2px(place(2, 2)), module, Tape::STOP_PARAM, Tape::STOP_LIGHT));
		sockets(module, {Tape::IN_L_INPUT, Tape::IN_R_INPUT, Tape::STOP_INPUT}, {Tape::DRIVE_INPUT, Tape::WOW_INPUT, Tape::AGE_INPUT}, {Tape::OUT_L_OUTPUT, Tape::OUT_R_OUTPUT});
	}
};

} // namespace

Model* modelJXMPTape = createModel<Tape, TapeWidget>("Tape");
