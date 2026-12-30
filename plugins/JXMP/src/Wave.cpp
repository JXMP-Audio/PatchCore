/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-WAVE: wavetable oscillator. POSITION walks through the waves of a table, MOVE lets it wander by itself. Polyphonic.
 */

#include "GridWidget.hpp"
#include "dsp/Wavetable.hpp"

namespace {

namespace wt = jxmp::wave;
const NVGcolor kBlue = nvgRGB(0x4f, 0x96, 0xff);

struct Wave : engine::Module {
	enum ParamIds { POSITION_PARAM, TABLE_PARAM, SUB_PARAM, MOVE_PARAM, RATE_PARAM, CV_PARAM, OCTAVE_PARAM, FINE_PARAM, LEVEL_PARAM, NUM_PARAMS };
	enum InputIds { PITCH_INPUT, POSITION_INPUT, MOVE_INPUT, TABLE_INPUT, NUM_INPUTS };
	enum OutputIds { OUT_OUTPUT, NUM_OUTPUTS };
	enum LightIds { NUM_LIGHTS };

	const wt::Tables& tables;
	wt::Voice voices[16];
	/** For the window */
	int table = 0;
	float at = 0.4f;

	Wave() : tables(wt::Tables::get()) {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(POSITION_PARAM, 0.f, 1.f, 0.4f, "Position", "%", 0.f, 100.f)->description = "Walks through the waves of the table: the sound changes smoothly.";
		configSwitch(TABLE_PARAM, 0.f, wt::kTables - 1.f, 0.f, "Table", {"Classic: sine, triangle, saw, square", "Pulse: square to thin", "Filter: a saw opens", "Vowel: U O A E I", "Organ: drawbars", "FM: a sine is bent", "Sync"})
		    ->description = "Seven families of waves.";
		configParam(SUB_PARAM, 0.f, 1.f, 0.f, "Sub", "%", 0.f, 100.f)->description = "A sine an octave below.";
		configParam(MOVE_PARAM, 0.f, 1.f, 0.f, "Move", "%", 0.f, 100.f)->description = "Lets the position wander up and down by itself.";
		configParam(RATE_PARAM, 0.f, 1.f, 0.35f, "Rate", " Hz", 200.f, 0.03f)->description = "How fast it wanders, 0.03 to 6 Hz.";
		configParam(CV_PARAM, -1.f, 1.f, 0.f, "Position CV amount", "%", 0.f, 100.f)->description = "How much the POSITION socket moves it: an envelope here is the classic.";
		configSwitch(OCTAVE_PARAM, -3.f, 3.f, 0.f, "Octave", {"-3", "-2", "-1", "0", "+1", "+2", "+3"});
		configParam(FINE_PARAM, -1.f, 1.f, 0.f, "Fine tune", " cents", 0.f, 100.f);
		configParam(LEVEL_PARAM, 0.f, 1.f, 1.f, "Level", "%", 0.f, 100.f);
		configInput(PITCH_INPUT, "V/Oct")->description = "Pitch, 1 V per octave (0 V = C4). Polyphonic.";
		configInput(POSITION_INPUT, "Position CV")->description = "Moves POSITION through the CV knob; 10 V = the whole table at 100 %.";
		configInput(MOVE_INPUT, "Move CV")->description = "Adds to MOVE, 10 % per volt.";
		configInput(TABLE_INPUT, "Table CV")->description = "Chooses the table, 1 V per table.";
		configOutput(OUT_OUTPUT, "Out")->description = "The wave, about ±5 V.";
		slow.setDivision(8);
	}

	void process(const ProcessArgs& args) override {
		const int channels = std::max(1, inputs[PITCH_INPUT].getChannels());
		if (slow.process()) {
			phase += 0.03f * std::pow(200.f, params[RATE_PARAM].getValue()) * args.sampleTime * 8.f;
			phase -= std::floor(phase);
			const float move = math::clamp(params[MOVE_PARAM].getValue() + inputs[MOVE_INPUT].getVoltage() / 10.f, 0.f, 1.f);
			const int next = math::clamp((int) std::round(params[TABLE_PARAM].getValue() + inputs[TABLE_INPUT].getVoltage()), 0, wt::kTables - 1);
			// Another table: the sound dips for a few ms, so it does not click
			if (next != table) {
				dip = std::max(0.f, dip - 8.f * args.sampleTime / 0.004f);
				if (dip <= 0.f)
					table = next;
			}
			else
				dip = std::min(1.f, dip + 8.f * args.sampleTime / 0.004f);
			for (int c = 0; c < channels; ++c) {
				goal[c] = math::clamp(params[POSITION_PARAM].getValue() + 0.5f * move * std::sin(2.f * float(M_PI) * phase)
				                          + params[CV_PARAM].getValue() * inputs[POSITION_INPUT].getPolyVoltage(c) / 10.f, 0.f, 1.f);
				const float volts = inputs[PITCH_INPUT].getPolyVoltage(c) + std::round(params[OCTAVE_PARAM].getValue()) + params[FINE_PARAM].getValue() / 12.f;
				if (volts != pitch[c]) {
					pitch[c] = volts;
					freq[c] = dsp::FREQ_C4 * std::pow(2.f, math::clamp(std::isfinite(volts) ? volts : 0.f, -8.f, 7.f));
				}
			}
			at = place[0];
			sub = params[SUB_PARAM].getValue();
			target = params[LEVEL_PARAM].getValue();
		}
		level += (target * dip - level) * std::min(1.f, 1500.f * args.sampleTime);
		const float glide = std::min(1.f, 300.f * args.sampleTime);
		for (int c = 0; c < channels; ++c) {
			place[c] += (goal[c] - place[c]) * glide;
			outputs[OUT_OUTPUT].setVoltage(math::clamp(voices[c].process(tables, table, freq[c], place[c], sub, args.sampleTime) * level, -12.f, 12.f), c);
		}
		outputs[OUT_OUTPUT].setChannels(channels);
	}

private:
	dsp::ClockDivider slow;
	float phase = 0.f, dip = 1.f, level = 0.f, target = 1.f, sub = 0.f;
	float place[16] = {}, goal[16] = {}, freq[16] = {}, pitch[16] = {NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN};
};

/** The table as a landscape: its waves one behind another, the one that plays is bright */
struct WaveWindow : JXMPWindow {
	Wave* module = nullptr;

	WaveWindow() { color = kBlue; }
	void lit(NVGcontext* vg) override {
		const wt::Tables& tables = wt::Tables::get();
		const NVGcolor on = jxmp::style::vfdTint(kBlue);
		const int table = module ? module->table : 0;
		const float at = module ? math::clamp(module->at, 0.f, 1.f) : 0.55f, w = box.size.x, h = box.size.y;
		const int rows = wt::kFrames;
		auto line = [&](float place, float width, NVGcolor c) {
			const float p = place * (rows - 1);
			const int f = std::min((int) p, rows - 2);
			const float* const a = tables.wave(table, f, 4);
			const float* const b = tables.wave(table, f + 1, 4);
			const float x0 = mm2px(3.f) + place * w * 0.2f, x1 = w * 0.74f + place * w * 0.2f - mm2px(1.f), y = h * 0.78f - place * h * 0.46f;
			nvgBeginPath(vg);
			for (int i = 0; i <= 96; ++i) {
				const int k = std::min(wt::kSize - 1, i * wt::kSize / 96);
				const float v = a[k] + (b[k] - a[k]) * (p - f), x = x0 + (x1 - x0) * i / 96.f;
				i ? nvgLineTo(vg, x, y - v * h * 0.028f) : nvgMoveTo(vg, x, y - v * h * 0.028f);
			}
			nvgLineJoin(vg, NVG_ROUND);
			nvgStrokeWidth(vg, width);
			nvgStrokeColor(vg, c);
			nvgStroke(vg);
		};
		for (int k = rows - 1; k >= 0; --k)
			line(k / float(rows - 1), 0.8f, color::alpha(on, 0.2f + 0.12f * (1.f - k / float(rows))));
		line(at, 3.6f, color::alpha(on, 0.25f));
		line(at, 1.6f, nvgRGB(0xf0, 0xf8, 0xff));
		jxmp::style::vfdText(vg, math::Vec(w - mm2px(2.4f), h * 0.86f), wt::tableName(table), 8.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, on);
	}
};

struct WaveWidget : JXMPGridWidget {
	WaveWidget(Wave* const module) {
		grid(module, "JX-WAVE", kBlue, "WAVE", "MOTION", "PITCH · LEVEL");
		window<WaveWindow>(module);
		cell(0, 0, "POSITION", Wave::POSITION_PARAM, 0.f, 1.f, percent());
		cell(0, 1, "TABLE", Wave::TABLE_PARAM, 0.f, 6.f, {{0.f, "1"}, {1.f, ""}, {2.f, ""}, {3.f, ""}, {4.f, ""}, {5.f, ""}, {6.f, "7"}}, jxmp::style::CAP_BLACK);
		cell(0, 2, "SUB", Wave::SUB_PARAM, 0.f, 1.f, percent());
		cell(1, 0, "MOVE", Wave::MOVE_PARAM, 0.f, 1.f, percent());
		cell(1, 1, "RATE", Wave::RATE_PARAM, 0.f, 1.f, ends(".03", "6Hz"));
		cell(1, 2, "CV", Wave::CV_PARAM, -1.f, 1.f, {{-1.f, "-"}, {-0.5f, ""}, {0.f, ""}, {0.5f, ""}, {1.f, "+"}}, jxmp::style::CAP_GREY);
		cell(2, 0, "OCTAVE", Wave::OCTAVE_PARAM, -3.f, 3.f, {{-3.f, "-3"}, {-2.f, ""}, {-1.f, ""}, {0.f, ""}, {1.f, ""}, {2.f, ""}, {3.f, "+3"}}, jxmp::style::CAP_BLACK);
		cell(2, 1, "FINE", Wave::FINE_PARAM, -1.f, 1.f, {{-1.f, "-1"}, {-0.5f, ""}, {0.f, ""}, {0.5f, ""}, {1.f, "+1"}}, jxmp::style::CAP_GREY);
		cell(2, 2, "LEVEL", Wave::LEVEL_PARAM, 0.f, 1.f, percent());
		sockets(module, {Wave::PITCH_INPUT, Wave::POSITION_INPUT}, {Wave::MOVE_INPUT, Wave::TABLE_INPUT}, {Wave::OUT_OUTPUT});
	}
};

} // namespace

Model* modelJXMPWavetable = createModel<Wave, WaveWidget>("Wavetable");
