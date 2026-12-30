/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-GLITCH: slices the sound on the beat and plays some slices stuttered, backwards, at half speed or cut short.
 */

#include "GridWidget.hpp"
#include "dsp/Glitch.hpp"
#include "plugincontext.hpp"

#include <atomic>

namespace {

namespace gl = jxmp::glitch;
const NVGcolor kLime = nvgRGB(0xa8, 0xdc, 0x4a);
const int kSizes[4] = {8, 4, 2, 1}, kPatterns[4] = {16, 32, 64, 0};

struct Glitch : engine::Module {
	enum ParamIds { CHANCE_PARAM, SIZE_PARAM, PATTERN_PARAM, REPEAT_PARAM, REVERSE_PARAM, SLOW_PARAM, CUT_PARAM, MIX_PARAM, NEW_PARAM, NUM_PARAMS };
	enum InputIds { IN_L_INPUT, IN_R_INPUT, CLOCK_INPUT, CHANCE_INPUT, NEW_INPUT, NUM_INPUTS };
	enum OutputIds { OUT_L_OUTPUT, OUT_R_OUTPUT, NUM_OUTPUTS };
	enum LightIds { NEW_LIGHT, NUM_LIGHTS };

	CardinalPluginContext* const pcontext;
	gl::Glitch core;
	gl::Settings set;
	std::atomic<uint32_t> seed{1};

	Glitch() : pcontext(static_cast<CardinalPluginContext*>(APP)) {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(CHANCE_PARAM, 0.f, 1.f, 0.4f, "Chance", "%", 0.f, 100.f)->description = "How many slices are played wrong. 0 = none, the sound goes through untouched.";
		configSwitch(SIZE_PARAM, 0.f, 3.f, 2.f, "Slice", {"1/2", "1/4", "1/8", "1/16"})->description = "Length of a slice.";
		configSwitch(PATTERN_PARAM, 0.f, 3.f, 0.f, "Pattern", {"1 bar", "2 bars", "4 bars", "Never the same"})->description = "When the same glitches come again.";
		configParam(REPEAT_PARAM, 0.f, 1.f, 1.f, "Repeat", "%", 0.f, 100.f)->description = "How often a slice stutters: its beginning two or four times.";
		configParam(REVERSE_PARAM, 0.f, 1.f, 0.5f, "Reverse", "%", 0.f, 100.f)->description = "How often the slice before is played backwards.";
		configParam(SLOW_PARAM, 0.f, 1.f, 0.4f, "Slow", "%", 0.f, 100.f)->description = "How often a slice runs at half speed, an octave lower.";
		configParam(CUT_PARAM, 0.f, 1.f, 0.4f, "Cut", "%", 0.f, 100.f)->description = "How often the second half of a slice is silent.";
		configParam(MIX_PARAM, 0.f, 1.f, 1.f, "Mix", "%", 0.f, 100.f);
		configButton(NEW_PARAM, "New pattern")->description = "Rolls the dice: other slices are played wrong.";
		configInput(IN_L_INPUT, "In L")->description = "Left, or mono.";
		configInput(IN_R_INPUT, "In R")->description = "Empty = the same as IN L.";
		configInput(CLOCK_INPUT, "Clock")->description = "A pulse every 1/16. Empty: it follows the transport.";
		configInput(CHANCE_INPUT, "Chance CV")->description = "Adds to CHANCE, 10 % per volt: 10 V glitches everything, for a fill.";
		configInput(NEW_INPUT, "New")->description = "A trigger rolls a new pattern.";
		configOutput(OUT_L_OUTPUT, "Out L")->description = "Left side of the result.";
		configOutput(OUT_R_OUTPUT, "Out R")->description = "Right side of the result.";
		configBypass(IN_L_INPUT, OUT_L_OUTPUT);
		configBypass(IN_R_INPUT, OUT_R_OUTPUT);
		slow.setDivision(32);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override { core.setSampleRate(e.sampleRate); }

	/** The place in sixteenths: pulses, else the transport, else a clock of its own */
	void follow(const ProcessArgs& args) {
		const bool pulse = clock.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 1.f);
		if (inputs[CLOCK_INPUT].isConnected()) {
			++since;
			if (pulse) {
				if (counting && since < args.sampleRate * 3.f)
					step = since;
				counting = true;
				since = 0;
				count = std::floor(count + 1.);
				place = count;
			}
			else
				place = count + std::min(0.999, since / step);
			block = 0;
			return;
		}
		counting = false;
		const bool known = pcontext && pcontext->bbtValid && pcontext->beatsPerMinute > 0.;
		step = args.sampleRate * 15. / (known ? pcontext->beatsPerMinute : 120.);
		if (known && pcontext->playing) {
			if (pcontext->processCounter != block) {
				block = pcontext->processCounter;
				const double tick = pcontext->ticksPerBeat > 0. ? pcontext->tick / pcontext->ticksPerBeat : 0.;
				const double now = ((pcontext->bar - 1.) * std::max(1, (int) pcontext->beatsPerBar) + (pcontext->beat - 1) + tick) * 4.;
				// Our own count runs with it; it is only set right when it went elsewhere, so no slice starts twice
				if (std::fabs(now - place) > 0.02)
					place = now;
			}
		}
		count = std::floor(place);
	}

	void process(const ProcessArgs& args) override {
		core.setSampleRate(args.sampleRate);
		follow(args);
		if (dice.process(params[NEW_PARAM].getValue() * 10.f + inputs[NEW_INPUT].getVoltage(), 0.1f, 1.f)) {
			seed = random::u32();
			flash = 1.f;
		}
		if (slow.process()) {
			set.chance = math::clamp(params[CHANCE_PARAM].getValue() + inputs[CHANCE_INPUT].getVoltage() / 10.f, 0.f, 1.f);
			for (int k = 0; k < 4; ++k)
				set.weight[k] = params[REPEAT_PARAM + k].getValue();
			set.size = kSizes[math::clamp((int) std::round(params[SIZE_PARAM].getValue()), 0, 3)];
			set.pattern = kPatterns[math::clamp((int) std::round(params[PATTERN_PARAM].getValue()), 0, 3)];
			set.seed = seed;
			set.mix = params[MIX_PARAM].getValue();
			flash = std::max(0.f, flash - 32.f * args.sampleTime * 4.f);
			lights[NEW_LIGHT].setBrightness(flash);
		}
		const float inL = inputs[IN_L_INPUT].getVoltageSum(), inR = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltageSum() : inL;
		float l, r;
		core.process(inL, inR, place, step, set, &l, &r);
		outputs[OUT_L_OUTPUT].setVoltage(math::clamp(l, -12.f, 12.f));
		outputs[OUT_R_OUTPUT].setVoltage(math::clamp(r, -12.f, 12.f));
		if (!inputs[CLOCK_INPUT].isConnected())
			place += 1. / step;
	}

	json_t* dataToJson() override {
		json_t* const root = json_object();
		json_object_set_new(root, "seed", json_integer(seed.load()));
		return root;
	}
	void dataFromJson(json_t* root) override {
		if (json_t* const j = json_object_get(root, "seed"))
			seed = (uint32_t) json_integer_value(j);
	}
	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		seed = 1;
	}

private:
	dsp::SchmittTrigger clock, dice;
	dsp::ClockDivider slow;
	double place = 0., step = 6000., count = 0., since = 0.;
	float flash = 0.f;
	bool counting = false;
	uint32_t block = 0;
};

/** The slices of this bar and what happens to each; the one that plays is lit */
struct GlitchWindow : JXMPWindow {
	Glitch* module = nullptr;

	GlitchWindow() { color = kLime; }
	void lit(NVGcontext* vg) override {
		namespace st = jxmp::style;
		const NVGcolor on = st::vfdTint(kLime);
		gl::Settings set;
		if (module)
			set = module->set;
		else
			set.chance = 0.6f, set.seed = 6;
		const int n = 16 / set.size, rows = n > 8 ? 2 : 1, columns = n / rows;
		const int64_t slice = module ? module->core.slice : 2, bar = slice - ((slice % n) + n) % n;
		const float pad = mm2px(2.6f), w = (box.size.x - 2 * pad) / columns, h = (box.size.y - 2 * pad) / rows;
		static const NVGcolor tint[5] = {on, nvgRGB(0xff, 0xc4, 0x4a), nvgRGB(0x6a, 0xc8, 0xff), nvgRGB(0xd0, 0x92, 0xff), nvgRGB(0xff, 0x6e, 0x5e)};
		for (int k = 0; k < n; ++k) {
			const gl::Action a = gl::action(set, bar + k);
			const bool now = bar + k == slice;
			const math::Rect r(pad + (k % columns) * w + 1.2f, pad + (k / columns) * h + 1.2f, w - 2.4f, h - 2.4f);
			nvgBeginPath(vg);
			nvgRoundedRect(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, 2.f);
			nvgFillColor(vg, color::alpha(tint[a], now ? 0.55f : a ? 0.18f : 0.05f));
			nvgFill(vg);
			nvgStrokeWidth(vg, now ? 1.4f : 0.7f);
			nvgStrokeColor(vg, color::alpha(tint[a], now ? 1.f : 0.4f));
			nvgStroke(vg);
			picture(vg, r.getCenter(), std::min(std::min(r.size.x, r.size.y) * 0.3f, 8.f), a, color::alpha(tint[a], now ? 1.f : a ? 0.85f : 0.25f));
		}
	}
	/** Stutter: bars; backwards: an arrow to the left; slow: a long wave; cut: half a block; plain: a dot */
	static void picture(NVGcontext* vg, math::Vec c, float s, gl::Action a, NVGcolor color) {
		nvgStrokeColor(vg, color);
		nvgFillColor(vg, color);
		nvgStrokeWidth(vg, 1.5f);
		nvgLineCap(vg, NVG_ROUND);
		nvgBeginPath(vg);
		switch (a) {
		case gl::REPEAT:
			for (int k = -1; k <= 1; ++k) {
				nvgMoveTo(vg, c.x + k * s * 0.7f, c.y - s);
				nvgLineTo(vg, c.x + k * s * 0.7f, c.y + s);
			}
			nvgStroke(vg);
			break;
		case gl::REVERSE:
			nvgMoveTo(vg, c.x + s, c.y - s);
			nvgLineTo(vg, c.x - s, c.y);
			nvgLineTo(vg, c.x + s, c.y + s);
			nvgClosePath(vg);
			nvgFill(vg);
			break;
		case gl::SLOW:
			for (int i = 0; i <= 16; ++i) {
				const float x = c.x + (i / 8.f - 1.f) * s * 1.15f, y = c.y - std::sin(i / 16.f * 2.f * float(M_PI)) * s * 0.8f;
				i ? nvgLineTo(vg, x, y) : nvgMoveTo(vg, x, y);
			}
			nvgStroke(vg);
			break;
		case gl::CUT:
			nvgRect(vg, c.x - s, c.y - s * 0.8f, s, s * 1.6f);
			nvgFill(vg);
			nvgBeginPath(vg);
			nvgRect(vg, c.x, c.y - s * 0.8f, s, s * 1.6f);
			nvgStrokeWidth(vg, 0.7f);
			nvgStroke(vg);
			break;
		default:
			nvgCircle(vg, c.x, c.y, 1.6f);
			nvgFill(vg);
		}
	}
};

struct GlitchWidget : JXMPGridWidget {
	GlitchWidget(Glitch* const module) {
		grid(module, "JX-GLITCH", kLime, "SLICES", "HOW OFTEN", "OUT");
		window<GlitchWindow>(module);
		cell(0, 0, "CHANCE", Glitch::CHANCE_PARAM, 0.f, 1.f, percent());
		cell(0, 1, "SLICE", Glitch::SIZE_PARAM, 0.f, 3.f, {{0.f, "1/2"}, {1.f, "1/4"}, {2.f, "1/8"}, {3.f, "1/16"}}, jxmp::style::CAP_BLACK);
		cell(0, 2, "PATTERN", Glitch::PATTERN_PARAM, 0.f, 3.f, {{0.f, "1"}, {1.f, "2"}, {2.f, "4"}, {3.f, "FREE"}}, jxmp::style::CAP_BLACK);
		cell(1, 0, "REPEAT", Glitch::REPEAT_PARAM, 0.f, 1.f, percent());
		cell(1, 1, "REVERSE", Glitch::REVERSE_PARAM, 0.f, 1.f, percent());
		cell(1, 2, "SLOW", Glitch::SLOW_PARAM, 0.f, 1.f, percent());
		cell(2, 0, "CUT", Glitch::CUT_PARAM, 0.f, 1.f, percent());
		cell(2, 1, "MIX", Glitch::MIX_PARAM, 0.f, 1.f, percent());
		name(2, 2, "NEW");
		addParam(createLightParamCentered<VCVLightBezel<WhiteLight>>(mm2px(place(2, 2)), module, Glitch::NEW_PARAM, Glitch::NEW_LIGHT));
		sockets(module, {Glitch::IN_L_INPUT, Glitch::IN_R_INPUT, Glitch::CLOCK_INPUT}, {Glitch::CHANCE_INPUT, Glitch::NEW_INPUT}, {Glitch::OUT_L_OUTPUT, Glitch::OUT_R_OUTPUT});
	}
};

} // namespace

Model* modelJXMPGlitch = createModel<Glitch, GlitchWidget>("Glitch");
