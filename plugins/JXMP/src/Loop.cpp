/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-LOOP: stereo looper up to 60 s. Record, layer over layer, undo, half speed, reverse; starts and ends on the bar of
 * the transport or on a clock and stays on it. The loop is saved with the patch.
 */

#include "JXMPWidget.hpp"
#include "dsp/Looper.hpp"
#include "dsp/SampleDecode.hpp"
#include "dsp/SampleFile.hpp"
#include "plugincontext.hpp"

#include <atomic>

namespace {

namespace lp = jxmp::looper;
namespace sm = jxmp::sampler;
const NVGcolor kIce = nvgRGB(0x45, 0xe0, 0xe0);
const int kBars[5] = {0, 1, 2, 4, 8};

struct Loop : engine::Module {
	enum ParamIds {
		REC_PARAM, PLAY_PARAM, UNDO_PARAM, CLEAR_PARAM, LOOP_PARAM, INPUT_PARAM, KEEP_PARAM, LENGTH_PARAM, SYNC_PARAM, HALF_PARAM, REVERSE_PARAM, NUM_PARAMS
	};
	enum InputIds { IN_L_INPUT, IN_R_INPUT, CLOCK_INPUT, REC_INPUT, PLAY_INPUT, UNDO_INPUT, NUM_INPUTS };
	enum OutputIds { OUT_L_OUTPUT, OUT_R_OUTPUT, START_OUTPUT, NUM_OUTPUTS };
	enum LightIds { ENUMS(REC_LIGHT, 2), PLAY_LIGHT, UNDO_LIGHT, CLEAR_LIGHT, HALF_LIGHT, REVERSE_LIGHT, NUM_LIGHTS };

	CardinalPluginContext* const pcontext;
	lp::Looper core;
	/** For the window */
	std::atomic<int> state{lp::EMPTY}, bars{0};
	std::atomic<long> length{0}, position{0};
	std::atomic<bool> dubbing{false};
	std::atomic<float> rate{48000.f};

	Loop() : pcontext(static_cast<CardinalPluginContext*>(APP)) {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configButton(REC_PARAM, "Record / overdub")->description = "First press records, the second ends the loop and plays it. From then on it adds layers until pressed again.";
		configButton(PLAY_PARAM, "Play / stop")->description = "Stops the loop, or plays it from the start.";
		configButton(UNDO_PARAM, "Undo / redo")->description = "Takes the last layer back, once more and it is there again. After CLEAR it brings the loop back.";
		configButton(CLEAR_PARAM, "Clear")->description = "Empties the looper. UNDO brings the loop back as long as nothing new is recorded.";
		configParam(LOOP_PARAM, 0.f, 1.f, 1.f, "Loop", "%", 0.f, 100.f)->description = "Loudness of the loop.";
		configParam(INPUT_PARAM, 0.f, 1.f, 1.f, "Input", "%", 0.f, 100.f)->description = "Loudness of what comes in, at the output. It is always recorded in full.";
		configParam(KEEP_PARAM, 0.f, 1.f, 1.f, "Keep", "%", 0.f, 100.f)->description = "What is left of the old layers after a round of overdubbing. Less than 100 % and they fade away.";
		configSwitch(LENGTH_PARAM, 0.f, 4.f, 0.f, "Length", {"Free", "1 bar", "2 bars", "4 bars", "8 bars"})
		    ->description = "Ends the recording by itself after so many bars (with a cable in CLOCK: pulses).";
		configSwitch(SYNC_PARAM, 0.f, 1.f, 1.f, "Sync", {"Free", "Sync (transport)"})
		    ->description = "SYNC: while the transport plays, recording starts and ends on a bar and the loop stays on it. FREE: at once.";
		configSwitch(HALF_PARAM, 0.f, 1.f, 0.f, "Half speed", {"Off", "On"})->description = "Twice as slow and an octave lower.";
		configSwitch(REVERSE_PARAM, 0.f, 1.f, 0.f, "Reverse", {"Off", "On"})->description = "Plays the loop backwards.";
		configInput(IN_L_INPUT, "In L")->description = "Sound to record (left, or mono).";
		configInput(IN_R_INPUT, "In R")->description = "Sound to record (right); empty = the same as IN L.";
		configInput(CLOCK_INPUT, "Clock")->description = "One pulse per bar, e.g. /4 of JX-CLK: the looper starts and ends on the pulses instead of the transport.";
		configInput(REC_INPUT, "Rec")->description = "A trigger presses REC.";
		configInput(PLAY_INPUT, "Play")->description = "A trigger presses PLAY.";
		configInput(UNDO_INPUT, "Undo")->description = "A trigger presses UNDO.";
		configOutput(OUT_L_OUTPUT, "Out L")->description = "The loop and the input (left).";
		configOutput(OUT_R_OUTPUT, "Out R")->description = "The loop and the input (right).";
		configOutput(START_OUTPUT, "Start")->description = "A trigger each time the loop starts again.";
		configBypass(IN_L_INPUT, OUT_L_OUTPUT);
		configBypass(IN_R_INPUT, OUT_R_OUTPUT);
		slow.setDivision(64);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		core.setRate(e.sampleRate);
		rate = e.sampleRate;
	}

	bool pressed(int button, int input) {
		return triggers[button].process(params[button].getValue() * 10.f + (input >= 0 ? inputs[input].getVoltage() : 0.f), 0.1f, 1.f);
	}

	/** Where the bars are: pulses, else the transport while it plays */
	lp::Grid grid(float dt) {
		lp::Grid g;
		const bool pulse = clock.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 1.f);
		if (inputs[CLOCK_INPUT].isConnected()) {
			g.on = true;
			g.line = pulse;
			wasPlaying = false;
			return g;
		}
		const bool playing = sync && pcontext->playing && pcontext->beatsPerBar > 0;
		if (playing) {
			if (!wasPlaying || pcontext->processCounter != block) {
				block = pcontext->processCounter;
				const double tick = pcontext->ticksPerBeat > 0.0 ? pcontext->tick / pcontext->ticksPerBeat : 0.0;
				inBar = ((pcontext->beat - 1) + tick) / pcontext->beatsPerBar + (pcontext->bar - 1);
			}
			else
				inBar += dt * pcontext->beatsPerMinute / 60.0 / pcontext->beatsPerBar;
			const double now = std::floor(inBar + 1e-9);
			g.on = true;
			if (!wasPlaying)
				g.line = inBar - now < 0.002;
			// The transport's own place may lie a hair behind ours: that is no new bar
			else if (now != bar && !(now == bar - 1 && inBar - now > 0.99))
				g.line = true;
			if (!wasPlaying || g.line)
				bar = now;
		}
		wasPlaying = playing;
		return g;
	}

	void process(const ProcessArgs& args) override {
		if (slow.process()) {
			settings.keep = params[KEEP_PARAM].getValue();
			settings.half = params[HALF_PARAM].getValue() > 0.5f;
			settings.reverse = params[REVERSE_PARAM].getValue() > 0.5f;
			settings.bars = kBars[math::clamp((int) std::round(params[LENGTH_PARAM].getValue()), 0, 4)];
			const bool known = pcontext && pcontext->bbtValid && pcontext->beatsPerMinute > 0.0;
			sync = known && params[SYNC_PARAM].getValue() > 0.5f;
			settings.barFrames = args.sampleRate * (known ? 60.0 / pcontext->beatsPerMinute * std::max(1, (int) pcontext->beatsPerBar) : 2.0);
			const lp::State s = core.state();
			state = s;
			bars = core.bars();
			length = core.length();
			position = core.position();
			dubbing = core.dubbing();
			blink = std::fmod(blink + args.sampleTime * 64 * 3.f, 1.f);
			const bool waits = blink < 0.5f;
			const bool red = s == lp::RECORD || core.dubbing() || ((s == lp::ARMED || s == lp::ENDING) && waits);
			lights[REC_LIGHT].setBrightness(core.dubbing() ? 0.35f : 0.f);
			lights[REC_LIGHT + 1].setBrightness(red);
			lights[PLAY_LIGHT].setBrightness(s == lp::PLAY || (s == lp::CUED && waits));
			lights[UNDO_LIGHT].setBrightness(core.undoable() ? 0.4f : 0.f);
			lights[CLEAR_LIGHT].setBrightness(params[CLEAR_PARAM].getValue());
			lights[HALF_LIGHT].setBrightness(settings.half);
			lights[REVERSE_LIGHT].setBrightness(settings.reverse);
			gains[0] = params[LOOP_PARAM].getValue();
			gains[1] = params[INPUT_PARAM].getValue();
		}
		if (pressed(REC_PARAM, REC_INPUT))
			core.record();
		if (pressed(PLAY_PARAM, PLAY_INPUT))
			core.play();
		if (pressed(UNDO_PARAM, UNDO_INPUT))
			core.undo();
		if (pressed(CLEAR_PARAM, -1))
			core.clear();

		const float inL = inputs[IN_L_INPUT].getVoltageSum(), inR = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltageSum() : inL;
		float l, r;
		core.process(inL, inR, settings, grid(args.sampleTime), &l, &r);
		if (core.started())
			start.trigger(1e-3f);
		for (int k = 0; k < 2; ++k)
			smooth[k] += (gains[k] - smooth[k]) * std::min(1.f, 200.f * args.sampleTime);
		auto out = [&](float loop, float in) { return math::clamp(loop * smooth[0] + (std::isfinite(in) ? in : 0.f) * smooth[1], -12.f, 12.f); };
		outputs[OUT_L_OUTPUT].setVoltage(out(l, inL));
		outputs[OUT_R_OUTPUT].setVoltage(out(r, inR));
		outputs[START_OUTPUT].setVoltage(start.process(args.sampleTime) ? 10.f : 0.f);
	}

	// ---- not the audio thread ----

	std::string file() { return system::join(getPatchStorageDirectory(), "loop.wav"); }

	void store() {
		const long n = core.length();
		const lp::State s = core.state();
		if (core.version() == saved || s == lp::RECORD || s == lp::ENDING)
			return;
		saved = core.version();
		try {
			if (n <= 0) {
				if (!getPatchStorageDirectory().empty() && system::isFile(file()))
					system::remove(file());
				return;
			}
			sm::SampleData d;
			d.rate = rate;
			d.stereo = true;
			d.l.resize(n);
			d.r.resize(n);
			for (long i = 0; i < n; ++i) {
				d.l[i] = core.data(0)[i] * 0.1f;
				d.r[i] = core.data(1)[i] * 0.1f;
			}
			system::writeFile(system::join(createPatchStorageDirectory(), "loop.wav"), sm::encodeWav(d));
		}
		catch (std::exception& e) {
			WARN("JX-LOOP: cannot save the loop into the patch: %s", e.what());
		}
	}

	void onAdd(const AddEvent& e) override {
		Module::onAdd(e);
		core.setRate(APP->engine->getSampleRate());
		rate = APP->engine->getSampleRate();
		if (core.length() || !system::isFile(file()))
			return;
		try {
			const std::vector<uint8_t> bytes = system::readFile(file());
			sm::SampleData d;
			std::string error;
			bool cut = false;
			if (!sm::decodeAudio(bytes.data(), bytes.size(), d, error, cut))
				return;
			for (float& v : d.l)
				v *= 10.f;
			for (float& v : d.r)
				v *= 10.f;
			core.load(d.l, d.stereo ? d.r : d.l, d.rate / rate.load(), loadBars, loadPlaying);
			saved = core.version();
		}
		catch (std::exception&) {
		}
	}
	void onRemove(const RemoveEvent& e) override {
		store();  // so Undo can bring the module back with its loop
		Module::onRemove(e);
	}
	void onSave(const SaveEvent& e) override {
		Module::onSave(e);
		store();
	}
	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		core.clear();
	}
	json_t* dataToJson() override {
		json_t* const root = json_object();
		json_object_set_new(root, "bars", json_integer(core.bars()));
		json_object_set_new(root, "playing", json_boolean(core.playing()));
		return root;
	}
	void dataFromJson(json_t* root) override {
		loadBars = math::clamp((int) json_integer_value(json_object_get(root, "bars")), 0, 4096);
		loadPlaying = json_is_true(json_object_get(root, "playing"));
	}

private:
	lp::Settings settings;
	dsp::SchmittTrigger triggers[4], clock;
	dsp::PulseGenerator start;
	dsp::ClockDivider slow;
	float gains[2] = {1.f, 1.f}, smooth[2] = {1.f, 1.f}, blink = 0.f;
	bool sync = false, wasPlaying = false, loadPlaying = false;
	int loadBars = 0, saved = 0;
	uint32_t block = 0;
	double inBar = 0.0, bar = 0.0;
};


/** The loop as a ring, a round is a round: the bright line is where it plays */
struct LoopWindow : widget::TransparentWidget {
	Loop* module = nullptr;

	static constexpr int kSpokes = 200;
	float peaks[kSpokes] = {};

	void step() override {
		TransparentWidget::step();
		if (!module)
			return;
		const long n = module->length;
		const float* const l = module->core.data(0);
		const float* const r = module->core.data(1);
		for (int i = 0; i < kSpokes; ++i) {
			float top = 0.f;
			if (n > 0 && l && r) {
				const long a = n * i / kSpokes, b = std::max(a + 1, n * (i + 1) / kSpokes), by = std::max(1L, (b - a) / 40);
				for (long k = a; k < b; k += by)
					top = std::max(top, std::max(std::fabs(l[k]), std::fabs(r[k])));
			}
			peaks[i] = std::min(1.f, std::sqrt(top / 8.f));
		}
	}

	void draw(const DrawArgs& args) override {
		jxmp::style::vfdWindow(args.vg, box.size, kIce);
		TransparentWidget::draw(args);
	}

	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1)
			drawLit(args.vg);
		TransparentWidget::drawLayer(args, layer);
	}

	void drawLit(NVGcontext* vg) {
		namespace st = jxmp::style;
		const float w = box.size.x, h = box.size.y, pad = st::vfdBezel(box.size);
		const int state = module ? module->state.load() : (int) lp::PLAY;
		const long length = module ? module->length.load() : 384000;
		const float at = module ? (length > 0 ? module->position.load() / (float) length : 0.f) : 0.31f, rate = module ? module->rate.load() : 48000.f;
		const bool dub = module && module->dubbing, recording = state == lp::RECORD || state == lp::ENDING;
		const NVGcolor ice = st::vfdTint(kIce), red = nvgRGB(0xff, 0x5a, 0x4a), amber = nvgRGB(0xff, 0xb0, 0x50), lit = recording ? red : ice;
		const math::Vec c(h / 2, h / 2);
		const float inner = h * 0.25f, reach = h * 0.17f;
		nvgSave(vg);
		nvgScissor(vg, pad, pad, w - 2 * pad, h - 2 * pad);
		// The ring
		nvgBeginPath(vg);
		nvgCircle(vg, c.x, c.y, inner);
		nvgStrokeWidth(vg, 0.7f);
		nvgStrokeColor(vg, color::alpha(lit, 0.45f));
		nvgStroke(vg);
		if (length > 0)
			for (int i = 0; i < kSpokes; ++i) {
				const float t = (i + 0.5f) / kSpokes, a = 2.f * float(M_PI) * t - 0.5f * float(M_PI), x = std::cos(a), y = std::sin(a);
				const float demo = std::exp(-std::fmod(t * 8.f, 1.f) * 3.f) * (std::fmod(t * 4.f, 1.f) < 0.5f ? 1.f : 0.7f);
				const float tall = 0.6f + reach * (module ? peaks[i] : demo);
				// What has just played glows and fades
				const float behind = module && module->params[Loop::REVERSE_PARAM].getValue() > 0.5f ? std::fmod(t - at + 1.f, 1.f) : std::fmod(at - t + 1.f, 1.f);
				const bool moves = state == lp::PLAY;
				nvgBeginPath(vg);
				nvgMoveTo(vg, c.x + x * (inner - 0.45f * tall), c.y + y * (inner - 0.45f * tall));
				nvgLineTo(vg, c.x + x * (inner + tall), c.y + y * (inner + tall));
				nvgStrokeWidth(vg, 1.1f);
				nvgStrokeColor(vg, color::alpha(lit, recording ? 0.85f : moves ? 0.38f + 0.62f * std::exp(-behind * 9.f) : 0.38f));
				nvgStroke(vg);
			}
		if (length > 0 && state == lp::PLAY) {
			const float a = 2.f * float(M_PI) * at - 0.5f * float(M_PI), x = std::cos(a), y = std::sin(a);
			nvgBeginPath(vg);
			nvgMoveTo(vg, c.x + x * (inner - reach * 0.6f), c.y + y * (inner - reach * 0.6f));
			nvgLineTo(vg, c.x + x * (inner + reach * 1.12f), c.y + y * (inner + reach * 1.12f));
			nvgStrokeWidth(vg, 1.6f);
			nvgStrokeColor(vg, dub ? amber : nvgRGB(0xf2, 0xff, 0xff));
			nvgStroke(vg);
		}
		// Inside: what it does now
		const float left = h + 4.f, right = w - pad - 6.f;
		static const char* const names[7] = {"EMPTY", "WAIT", "REC", "ENDS", "PLAY", "STOP", "WAIT"};
		st::vfdText(vg, c, dub ? "DUB" : names[state], state == lp::EMPTY ? 9.f : 11.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, dub ? amber : lit);
		// Beside: how long it is and how it runs
		auto line = [&](int row, const char* name, const std::string& value, bool on) {
			const float y = h * (0.2f + 0.2f * row);
			st::vfdText(vg, math::Vec(left, y), name, 7.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, color::alpha(ice, 0.6f));
			st::vfdText(vg, math::Vec(right, y), value, 9.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, color::alpha(lit, on ? 1.f : 0.45f));
		};
		const float seconds = length / rate, now = recording ? seconds : at * seconds;
		line(0, "LENGTH", length > 0 && !recording ? string::f("%.2f S", seconds) : "-", length > 0);
		line(1, "NOW", length > 0 ? string::f("%.2f S", now) : "-", length > 0);
		const int bars = module ? (recording ? 0 : module->bars.load()) : 4;
		line(2, "BARS", length > 0 && bars ? string::f("%d", bars) : length > 0 && !recording ? "FREE" : "-", length > 0);
		const bool half = module && module->params[Loop::HALF_PARAM].getValue() > 0.5f, back = module && module->params[Loop::REVERSE_PARAM].getValue() > 0.5f;
		line(3, "SPEED", std::string(back ? "-" : "") + (half ? "1/2" : "1"), true);
		nvgRestore(vg);
		st::vfdGlare(vg, box.size);
	}
};


struct LoopWidget : JXMPModuleWidget {
	LoopWidget(Loop* const module) {
		namespace st = jxmp::style;
		setup(module, "JX-LOOP", kIce, 18);
		styled();
		const float xs[4] = {14.f, 35.2f, 56.4f, 77.6f}, size = 7.5f;
		LoopWindow* const window = new LoopWindow;
		window->module = module;
		window->box = math::Rect(mm2px(math::Vec(5.5f, 18.5f)), mm2px(math::Vec(80.4f, 41.f)));
		addChild(window);

		section(4.f, 62.f, 83.4f, 16.5f, "LOOP");
		const char* const buttons[4] = {"REC / DUB", "PLAY", "UNDO", "CLEAR"};
		for (int k = 0; k < 4; ++k)
			label(math::Vec(xs[k], 65.8f), buttons[k], size);
		addParam(createLightParamCentered<VCVLightBezel<GreenRedLight>>(mm2px(math::Vec(xs[0], 72.8f)), module, Loop::REC_PARAM, Loop::REC_LIGHT));
		addParam(createLightParamCentered<VCVLightBezel<GreenLight>>(mm2px(math::Vec(xs[1], 72.8f)), module, Loop::PLAY_PARAM, Loop::PLAY_LIGHT));
		addParam(createLightParamCentered<VCVLightBezel<WhiteLight>>(mm2px(math::Vec(xs[2], 72.8f)), module, Loop::UNDO_PARAM, Loop::UNDO_LIGHT));
		addParam(createLightParamCentered<VCVLightBezel<WhiteLight>>(mm2px(math::Vec(xs[3], 72.8f)), module, Loop::CLEAR_PARAM, Loop::CLEAR_LIGHT));

		section(4.f, 80.5f, 83.4f, 19.5f, "SOUND");
		const char* const knobs[3] = {"LOOP", "INPUT", "KEEP"};
		const std::vector<st::Mark> percent = {{0.f, "0"}, {0.25f, ""}, {0.5f, ""}, {0.75f, ""}, {1.f, "100"}};
		const float third[3] = {17.f, 45.72f, 74.4f};
		for (int k = 0; k < 3; ++k) {
			label(math::Vec(third[k], 84.f), knobs[k], size);
			knob(math::Vec(third[k], 92.f), Loop::LOOP_PARAM + k, 8.5f, k ? st::CAP_WHITE : st::CAP_MAIN, 0.f, 1.f, percent);
		}

		section(4.f, 101.5f, 83.4f, 16.5f, "TIME");
		label(math::Vec(xs[0], 104.8f), "LENGTH", size);
		knob(math::Vec(xs[0], 111.5f), Loop::LENGTH_PARAM, 6.5f, st::CAP_WHITE, 0.f, 4.f, {{0.f, "FREE"}, {1.f, ""}, {2.f, ""}, {3.f, ""}, {4.f, "8"}});
		toggle(math::Vec(xs[1] - 3.f, 110.5f), Loop::SYNC_PARAM, 2, {});
		ledLegends(math::Vec(xs[1] - 3.f, 110.5f), 2, {"SYNC", "FREE"});
		label(math::Vec(xs[2] + 1.f, 104.8f), "HALF", size);
		addParam(createLightParamCentered<VCVLightBezelLatch<WhiteLight>>(mm2px(math::Vec(xs[2] + 1.f, 111.8f)), module, Loop::HALF_PARAM, Loop::HALF_LIGHT));
		label(math::Vec(xs[3], 104.8f), "REVERSE", size);
		addParam(createLightParamCentered<VCVLightBezelLatch<WhiteLight>>(mm2px(math::Vec(xs[3], 111.8f)), module, Loop::REVERSE_PARAM, Loop::REVERSE_LIGHT));

		// Back: sockets
		for (int i = 0; i < 3; ++i) {
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(16.f, 38.f + i * 22.f)), module, Loop::IN_L_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(45.72f, 38.f + i * 22.f)), module, Loop::REC_INPUT + i));
			addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(75.4f, 38.f + i * 22.f)), module, Loop::OUT_L_OUTPUT + i));
		}
	}
};

} // namespace

Model* modelJXMPLoop = createModel<Loop, LoopWidget>("Loop");
