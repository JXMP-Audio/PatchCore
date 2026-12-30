/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-EQ: stereo equalizer with four bands. The window shows the curve and, behind it, the sound that comes out; the
 * four points are dragged with the mouse (the wheel sets Q). CV for the gain and the frequency of every band.
 */

#include "JXMPWidget.hpp"
#include "dsp/Eq.hpp"

#include <atomic>

namespace {

namespace eq = jxmp::eq;
const NVGcolor kBlue = nvgRGB(0x8c, 0x9b, 0xff);
constexpr float kLow = 20.f, kHigh = 20000.f, kRange = 18.f;

struct Eq : engine::Module {
	enum ParamIds {
		ENUMS(FREQ_PARAM, 4), ENUMS(GAIN_PARAM, 4), ENUMS(Q_PARAM, 4), LOW_MODE_PARAM, HIGH_MODE_PARAM, LEVEL_PARAM, ON_PARAM, NUM_PARAMS
	};
	enum InputIds { IN_L_INPUT, IN_R_INPUT, ENUMS(GAIN_INPUT, 4), ENUMS(FREQ_INPUT, 4), NUM_INPUTS };
	enum OutputIds { OUT_L_OUTPUT, OUT_R_OUTPUT, NUM_OUTPUTS };
	enum LightIds { ON_LIGHT, NUM_LIGHTS };

	static constexpr int kFft = 4096;
	/** What comes out, for the window; torn reads do no harm there */
	std::atomic<float> recent[kFft];
	std::atomic<int> recentAt{0};
	/** The bands as they are now, CV included */
	std::atomic<float> showHz[4], showGain[4];
	std::atomic<float> showRate{48000.f};

	Eq() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		static const char* const names[4] = {"Low", "Low mid", "High mid", "High"};
		static const float hz[4] = {100.f, 400.f, 2500.f, 8000.f};
		for (int i = 0; i < 4; ++i) {
			const std::string n = names[i];
			configParam(FREQ_PARAM + i, std::log2(kLow), std::log2(kHigh), std::log2(hz[i]), n + " frequency", " Hz", 2.f)->description = "Where this band works.";
			configParam(GAIN_PARAM + i, -kRange, kRange, 0.f, n + " gain", " dB")->description = i == 0 || i == 3 ? "How much louder or quieter this end of the sound gets (not used as a CUT)." : "How much louder or quieter the sound gets around the frequency.";
			configParam(Q_PARAM + i, std::log2(0.3f), std::log2(12.f), i == 0 || i == 3 ? std::log2(0.7f) : 0.f, n + " Q", "", 2.f)->description = "Narrow (high) or wide (low).";
			configInput(GAIN_INPUT + i, string::f("Gain %d", i + 1))->description = "Adds to the gain of the " + string::lowercase(n) + " band, 3 dB per volt.";
			configInput(FREQ_INPUT + i, string::f("Freq %d", i + 1))->description = "Moves the frequency of the " + string::lowercase(n) + " band, 1 octave per volt.";
			showHz[i] = hz[i];
			showGain[i] = 0.f;
		}
		configSwitch(LOW_MODE_PARAM, 0.f, 1.f, 0.f, "Low band", {"Shelf", "Cut (low cut)"})->description = "SHELF lifts or lowers the lows, CUT takes away everything below the frequency.";
		configSwitch(HIGH_MODE_PARAM, 0.f, 1.f, 0.f, "High band", {"Shelf", "Cut (high cut)"})->description = "SHELF lifts or lowers the highs, CUT takes away everything above the frequency.";
		configParam(LEVEL_PARAM, -kRange, kRange, 0.f, "Level", " dB")->description = "Loudness after the bands.";
		configSwitch(ON_PARAM, 0.f, 1.f, 1.f, "Equalizer", {"Off", "On"})->description = "Off lets the sound through untouched, to compare.";
		configInput(IN_L_INPUT, "In L")->description = "Sound (left, or mono).";
		configInput(IN_R_INPUT, "In R")->description = "Sound (right); empty = the same as IN L.";
		configOutput(OUT_L_OUTPUT, "Out L")->description = "The equalized sound (left).";
		configOutput(OUT_R_OUTPUT, "Out R")->description = "The equalized sound (right).";
		configBypass(IN_L_INPUT, OUT_L_OUTPUT);
		configBypass(IN_R_INPUT, OUT_R_OUTPUT);
		for (std::atomic<float>& v : recent)
			v = 0.f;
		divider.setDivision(16);
		lightDivider.setDivision(256);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		core.setRate(e.sampleRate);
		showRate = e.sampleRate;
		first = true;
	}

	/** The knobs without CV: what the window shows without a module's sound */
	eq::Settings knobs() {
		eq::Settings s;
		for (int i = 0; i < 4; ++i)
			s.band[i] = {std::exp2(params[FREQ_PARAM + i].getValue()), params[GAIN_PARAM + i].getValue(), std::exp2(params[Q_PARAM + i].getValue()), false};
		s.band[0].cut = params[LOW_MODE_PARAM].getValue() > 0.5f;
		s.band[3].cut = params[HIGH_MODE_PARAM].getValue() > 0.5f;
		s.level = params[LEVEL_PARAM].getValue();
		return s;
	}

	void process(const ProcessArgs& args) override {
		if (divider.process() || first) {
			float now[NUM_PARAMS + 8];
			for (int i = 0; i < NUM_PARAMS; ++i)
				now[i] = params[i].getValue();
			for (int i = 0; i < 4; ++i) {
				now[NUM_PARAMS + i] = inputs[GAIN_INPUT + i].getVoltageSum();
				now[NUM_PARAMS + 4 + i] = inputs[FREQ_INPUT + i].getVoltageSum();
			}
			if (first || !std::equal(now, now + NUM_PARAMS + 8, seen)) {
				std::copy(now, now + NUM_PARAMS + 8, seen);
				eq::Settings s = knobs();
				for (int i = 0; i < 4; ++i) {
					s.band[i].gain = eq::pick(s.band[i].gain + 3.f * now[NUM_PARAMS + i], -24.f, 24.f, 0.f);
					s.band[i].hz = eq::pick(s.band[i].hz * std::exp2(math::clamp(now[NUM_PARAMS + 4 + i], -12.f, 12.f)), kLow, kHigh, 1000.f);
					showGain[i] = s.band[i].gain;
					showHz[i] = s.band[i].hz;
				}
				if (now[ON_PARAM] < 0.5f)
					s = eq::Settings();  // flat: the filters let everything through as it is
				core.set(s, first);
				first = false;
			}
		}
		float left = inputs[IN_L_INPUT].getVoltageSum(), right = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltageSum() : left;
		core.process(left, right);
		outputs[OUT_L_OUTPUT].setVoltage(math::clamp(left, -12.f, 12.f));
		outputs[OUT_R_OUTPUT].setVoltage(math::clamp(right, -12.f, 12.f));
		const int at = recentAt.load(std::memory_order_relaxed);
		recent[at].store(0.5f * (left + right), std::memory_order_relaxed);
		recentAt.store((at + 1) % kFft, std::memory_order_relaxed);
		if (lightDivider.process())
			lights[ON_LIGHT].setBrightness(params[ON_PARAM].getValue());
	}

private:
	eq::Equalizer core;
	dsp::ClockDivider divider, lightDivider;
	float seen[NUM_PARAMS + 8] = {};
	bool first = true;
};


struct EqWindow : widget::OpaqueWidget {
	Eq* module = nullptr;

	static constexpr int kPoints = 160;
	float spectrum[kPoints] = {};
	dsp::RealFFT fft{Eq::kFft};
	/** pffft wants aligned memory */
	alignas(16) float wave[Eq::kFft], bins[Eq::kFft];
	double lastTime = 0.0;
	int held = -1, hovered = -1;
	math::Vec mouse;
	float before[2] = {};

	float pad() const { return jxmp::style::vfdBezel(box.size); }
	float xOf(float hz) const { return pad() + (box.size.x - 2 * pad()) * std::log(hz / kLow) / std::log(kHigh / kLow); }
	float hzOf(float x) const { return kLow * std::pow(kHigh / kLow, math::clamp((x - pad()) / (box.size.x - 2 * pad()), 0.f, 1.f)); }
	float yOf(float db) const { return box.size.y / 2 - db / (kRange + 3.f) * (box.size.y / 2 - pad()); }
	float dbOf(float y) const { return math::clamp((box.size.y / 2 - y) / (box.size.y / 2 - pad()) * (kRange + 3.f), -kRange, kRange); }

	bool cut(int i) const {
		return module && ((i == 0 && module->params[Eq::LOW_MODE_PARAM].getValue() > 0.5f) || (i == 3 && module->params[Eq::HIGH_MODE_PARAM].getValue() > 0.5f));
	}
	math::Vec point(int i) const {
		static const float demo[4][2] = {{90.f, 5.f}, {420.f, -7.f}, {2600.f, 6.f}, {9000.f, 3.f}};
		const float hz = module ? std::exp2(module->params[Eq::FREQ_PARAM + i].getValue()) : demo[i][0];
		const float gain = module ? module->params[Eq::GAIN_PARAM + i].getValue() : demo[i][1];
		return math::Vec(xOf(hz), yOf(cut(i) ? 0.f : gain));
	}
	int pointAt(math::Vec p) const {
		int best = -1;
		float nearest = 9.f * 9.f;
		for (int i = 0; i < 4; ++i) {
			const float d = point(i).minus(p).square();
			if (d < nearest) {
				nearest = d;
				best = i;
			}
		}
		return best;
	}

	void onHover(const HoverEvent& e) override {
		OpaqueWidget::onHover(e);
		hovered = pointAt(e.pos);
	}
	void onLeave(const LeaveEvent& e) override { hovered = -1; }
	void onButton(const ButtonEvent& e) override {
		if (module && e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			held = pointAt(e.pos);
			mouse = e.pos;
			if (held >= 0) {
				before[0] = module->params[Eq::FREQ_PARAM + held].getValue();
				before[1] = module->params[Eq::GAIN_PARAM + held].getValue();
				APP->scene->rack->touchedParam = nullptr;
				e.consume(this);
				return;
			}
		}
		OpaqueWidget::onButton(e);
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (!module || held < 0 || e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		// Ctrl moves it finely
		const float slow = (APP->window->getMods() & RACK_MOD_MASK) == RACK_MOD_CTRL ? 0.2f : 1.f;
		mouse = mouse.plus(e.mouseDelta.mult(slow / getAbsoluteZoom()));
		module->params[Eq::FREQ_PARAM + held].setValue(std::log2(hzOf(mouse.x)));
		if (!cut(held))
			module->params[Eq::GAIN_PARAM + held].setValue(dbOf(mouse.y));
	}
	void push(int param, float from, history::ComplexAction* to) {
		const float now = module->params[param].getValue();
		if (now == from)
			return;
		history::ParamChange* const h = new history::ParamChange;
		h->name = "move JX-EQ band";
		h->moduleId = module->id;
		h->paramId = param;
		h->oldValue = from;
		h->newValue = now;
		to->push(h);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (!module || held < 0 || e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		history::ComplexAction* const h = new history::ComplexAction;
		h->name = "move JX-EQ band";
		push(Eq::FREQ_PARAM + held, before[0], h);
		push(Eq::GAIN_PARAM + held, before[1], h);
		if (h->isEmpty())
			delete h;
		else
			APP->history->push(h);
		held = -1;
	}
	/** Back to flat */
	void onDoubleClick(const DoubleClickEvent& e) override {
		if (!module || hovered < 0)
			return;
		const float from = module->params[Eq::GAIN_PARAM + hovered].getValue();
		module->params[Eq::GAIN_PARAM + hovered].setValue(0.f);
		history::ComplexAction* const h = new history::ComplexAction;
		h->name = "reset JX-EQ band";
		push(Eq::GAIN_PARAM + hovered, from, h);
		if (h->isEmpty())
			delete h;
		else
			APP->history->push(h);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		const int i = held >= 0 ? held : pointAt(e.pos);
		if (!module || i < 0)
			return OpaqueWidget::onHoverScroll(e);
		engine::ParamQuantity* const q = module->paramQuantities[Eq::Q_PARAM + i];
		const float from = q->getValue();
		q->setValue(from + (e.scrollDelta.y > 0 ? 0.15f : -0.15f));
		history::ComplexAction* const h = new history::ComplexAction;
		h->name = "set JX-EQ Q";
		push(Eq::Q_PARAM + i, from, h);
		if (h->isEmpty())
			delete h;
		else
			APP->history->push(h);
		e.consume(this);
	}

	void step() override {
		OpaqueWidget::step();
		if (!module)
			return;
		const double now = system::getTime();
		const float passed = math::clamp((float) (now - lastTime), 0.f, 0.2f);
		if (passed < 0.03f)
			return;
		lastTime = now;
		const int at = module->recentAt.load(std::memory_order_relaxed);
		float loud = 0.f;
		for (int i = 0; i < Eq::kFft; ++i) {
			const float v = module->recent[(at + i) % Eq::kFft].load(std::memory_order_relaxed);
			loud = std::max(loud, std::fabs(v));
			wave[i] = v * (0.5f - 0.5f * std::cos(2.f * float(M_PI) * i / Eq::kFft));
		}
		const bool silent = loud < 1e-4f;
		if (!silent)
			fft.rfft(wave, bins);
		const float rate = module->showRate.load();
		for (int p = 0; p < kPoints; ++p) {
			float height = 0.f;
			if (!silent) {
				// The strongest bin in this part of the window, 3 dB per octave up: a full mix looks level
				const float a = kLow * std::pow(kHigh / kLow, p / (float) kPoints), b = a * std::pow(kHigh / kLow, 1.5f / kPoints);
				const int from = std::max(1, (int) (a / rate * Eq::kFft)), to = std::min(Eq::kFft / 2 - 1, std::max(from, (int) (b / rate * Eq::kFft)));
				float most = 0.f;
				for (int i = from; i <= to; ++i)
					most = std::max(most, bins[2 * i] * bins[2 * i] + bins[2 * i + 1] * bins[2 * i + 1]);
				const float db = 10.f * std::log10(most * 16.f / ((float) Eq::kFft * Eq::kFft * 25.f) + 1e-12f) + 3.f * std::log2(a / 1000.f);
				height = math::clamp((db + 66.f) / 72.f, 0.f, 1.f);
			}
			spectrum[p] = height > spectrum[p] ? spectrum[p] + (height - spectrum[p]) * 0.6f : std::max(height, spectrum[p] - passed * 0.9f);
		}
	}

	void draw(const DrawArgs& args) override {
		jxmp::style::vfdWindow(args.vg, box.size, kBlue);
		OpaqueWidget::draw(args);
	}

	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1)
			drawLit(args.vg);
		OpaqueWidget::drawLayer(args, layer);
	}

	void drawLit(NVGcontext* vg) {
		namespace st = jxmp::style;
		const float w = box.size.x, h = box.size.y, p = pad();
		nvgSave(vg);
		nvgScissor(vg, p, p, w - 2 * p, h - 2 * p);
		// Grid: decades and 6 dB steps
		for (const float hz : {50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f}) {
			const bool main = hz == 100.f || hz == 1000.f || hz == 10000.f;
			nvgBeginPath(vg);
			nvgRect(vg, xOf(hz) - 0.25f, p, 0.5f, h - 2 * p);
			nvgFillColor(vg, color::alpha(kBlue, main ? 0.22f : 0.09f));
			nvgFill(vg);
			if (main)
				st::vfdText(vg, math::Vec(xOf(hz) + 2.f, h - p - 4.5f), hz < 1000.f ? "100" : hz < 5000.f ? "1K" : "10K", 6.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, color::alpha(kBlue, 0.7f));
		}
		for (int db = -12; db <= 12; db += 6) {
			nvgBeginPath(vg);
			nvgRect(vg, p, yOf(db) - 0.25f, w - 2 * p, 0.5f);
			nvgFillColor(vg, color::alpha(kBlue, db == 0 ? 0.3f : 0.09f));
			nvgFill(vg);
		}
		// The sound
		nvgBeginPath(vg);
		nvgMoveTo(vg, p, h - p);
		for (int i = 0; i < kPoints; ++i) {
			const float t = (i + 0.5f) / kPoints;
			const float v = module ? spectrum[i] : 0.62f * std::exp(-2.5f * (t - 0.3f) * (t - 0.3f) / 0.25f) * (0.8f + 0.2f * std::sin(i * 1.7f) * std::sin(i * 0.37f));
			nvgLineTo(vg, p + (w - 2 * p) * t, h - p - (h - 2 * p) * v);
		}
		nvgLineTo(vg, w - p, h - p);
		nvgClosePath(vg);
		nvgFillPaint(vg, nvgLinearGradient(vg, 0, h * 0.2f, 0, h, color::alpha(kBlue, 0.42f), color::alpha(kBlue, 0.08f)));
		nvgFill(vg);
		// The curve, with CV
		eq::Settings s;
		const bool on = !module || module->params[Eq::ON_PARAM].getValue() > 0.5f;
		const float rate = module ? module->showRate.load() : 48000.f;
		if (module) {
			s = module->knobs();
			for (int i = 0; i < 4; ++i) {
				if (module->inputs[Eq::GAIN_INPUT + i].isConnected())
					s.band[i].gain = module->showGain[i];
				if (module->inputs[Eq::FREQ_INPUT + i].isConnected())
					s.band[i].hz = module->showHz[i];
			}
		}
		else {
			s.band[0] = {90.f, 5.f, 0.7f, false};
			s.band[1] = {420.f, -7.f, 1.6f, false};
			s.band[2] = {2600.f, 6.f, 1.2f, false};
			s.band[3] = {9000.f, 3.f, 0.7f, false};
		}
		eq::Shape shapes[4];
		for (int i = 0; i < 4; ++i)
			shapes[i] = eq::shapeOf(s.band[i], i, rate);
		const NVGcolor lit = on ? st::vfdTint(kBlue) : color::alpha(kBlue, 0.35f);
		for (int pass = 0; pass < 2; ++pass) {
			nvgBeginPath(vg);
			for (int i = 0; i <= 200; ++i) {
				const float x = p + (w - 2 * p) * i / 200.f, hz = hzOf(x);
				float power = 1.f;
				for (const eq::Shape& shape : shapes)
					power *= eq::power(shape, hz, rate);
				const float y = yOf(math::clamp(eq::toDb(power) + s.level, -60.f, 60.f));
				i ? nvgLineTo(vg, x, y) : nvgMoveTo(vg, x, y);
			}
			nvgStrokeWidth(vg, pass ? 1.3f : 4.f);
			nvgStrokeColor(vg, pass ? lit : color::alpha(lit, on ? 0.16f : 0.05f));
			nvgLineJoin(vg, NVG_ROUND);
			nvgStroke(vg);
		}
		// The points
		for (int i = 0; i < 4; ++i) {
			const math::Vec c = point(i);
			const bool lively = i == held || (held < 0 && i == hovered);
			nvgBeginPath(vg);
			nvgCircle(vg, c.x, c.y, lively ? 6.2f : 5.2f);
			nvgFillColor(vg, lively ? kBlue : nvgRGB(0x16, 0x18, 0x26));
			nvgFill(vg);
			nvgStrokeWidth(vg, 1.f);
			nvgStrokeColor(vg, lit);
			nvgStroke(vg);
			st::text(vg, c.plus(math::Vec(0.f, 0.3f)), string::f("%d", i + 1), 7.f, lively ? nvgRGB(0x10, 0x12, 0x20) : lit, st::FONT_LABEL, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
		const int told = held >= 0 ? held : hovered;
		if (module && told >= 0) {
			const eq::Settings k = module->knobs();
			const eq::Band& b = k.band[told];
			std::string text = b.hz < 1000.f ? string::f("%.0f HZ", b.hz) : string::f("%.2f KHZ", b.hz / 1000.f);
			text += cut(told) ? "  CUT" : string::f("  %+.1f DB", b.gain);
			st::vfdText(vg, math::Vec(w - p - 5.f, p + 7.f), text + string::f("  Q %.1f", b.q), 7.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, st::vfdTint(kBlue));
		}
		else if (!on)
			st::vfdText(vg, math::Vec(w - p - 5.f, p + 7.f), "OFF", 7.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, st::vfdTint(kBlue));
		nvgRestore(vg);
		st::vfdGlare(vg, box.size);
	}
};


struct EqWidget : JXMPModuleWidget {
	EqWidget(Eq* const module) {
		namespace st = jxmp::style;
		setup(module, "JX-EQ", kBlue, 20);
		styled();
		const float xs[4] = {14.f, 38.f, 62.5f, 87.f}, size = 7.f;
		EqWindow* const window = new EqWindow;
		window->module = module;
		window->box = math::Rect(mm2px(math::Vec(5.5f, 18.5f)), mm2px(math::Vec(90.6f, 31.f)));
		addChild(window);

		const char* const bands[4] = {"1 LOW", "2 LOW MID", "3 HIGH MID", "4 HIGH"};
		const std::vector<st::Mark> hz = {{std::log2(20.f), "20"}, {std::log2(100.f), ""}, {std::log2(1000.f), ""}, {std::log2(10000.f), ""}, {std::log2(20000.f), "20k"}};
		const std::vector<st::Mark> db = {{-18.f, "-18"}, {-9.f, ""}, {0.f, ""}, {9.f, ""}, {18.f, "+18"}};
		const std::vector<st::Mark> q = {{std::log2(0.3f), "WIDE"}, {std::log2(12.f), "NARROW"}};
		for (int i = 0; i < 4; ++i) {
			section(xs[i] - 11.f, 52.5f, 22.f, 49.f, bands[i]);
			label(math::Vec(xs[i], 56.f), "FREQ", size);
			knob(math::Vec(xs[i], 63.f), Eq::FREQ_PARAM + i, 8.f, st::CAP_WHITE, std::log2(kLow), std::log2(kHigh), hz);
			label(math::Vec(xs[i], 74.f), "GAIN", size);
			knob(math::Vec(xs[i], 81.5f), Eq::GAIN_PARAM + i, 9.f, st::CAP_MAIN, -kRange, kRange, db);
			label(math::Vec(xs[i], 92.8f), "Q", size);
			knob(math::Vec(xs[i], 98.f), Eq::Q_PARAM + i, 5.5f, st::CAP_GREY, std::log2(0.3f), std::log2(12.f), {});
		}
		section(4.f, 103.5f, 93.6f, 14.f, "SHAPE · OUTPUT");
		toggle(math::Vec(xs[0], 111.f), Eq::LOW_MODE_PARAM, 2, {});
		ledLegends(math::Vec(xs[0], 111.f), 2, {"CUT", "SHELF"});
		toggle(math::Vec(xs[3] - 3.f, 111.f), Eq::HIGH_MODE_PARAM, 2, {});
		ledLegends(math::Vec(xs[3] - 3.f, 111.f), 2, {"CUT", "SHELF"});
		label(math::Vec(xs[1], 106.f), "ON", size);
		addParam(createLightParamCentered<VCVLightBezelLatch<WhiteLight>>(mm2px(math::Vec(xs[1], 112.3f)), module, Eq::ON_PARAM, Eq::ON_LIGHT));
		label(math::Vec(xs[2], 106.f), "LEVEL", size);
		knob(math::Vec(xs[2], 112.3f), Eq::LEVEL_PARAM, 6.5f, st::CAP_GREY, -kRange, kRange, db);

		// Back: sockets
		addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(14.f, 38.f)), module, Eq::IN_L_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(14.f, 60.f)), module, Eq::IN_R_INPUT));
		for (int i = 0; i < 4; ++i) {
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(38.f, 38.f + i * 22.f)), module, Eq::GAIN_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(60.f, 38.f + i * 22.f)), module, Eq::FREQ_INPUT + i));
		}
		addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(86.f, 38.f)), module, Eq::OUT_L_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(86.f, 60.f)), module, Eq::OUT_R_OUTPUT));
	}
};

} // namespace

Model* modelJXMPEqualizer = createModel<Eq, EqWidget>("Equalizer");
