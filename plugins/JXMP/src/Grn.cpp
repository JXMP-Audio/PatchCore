/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-GRN: granular texture. Plays short pieces (grains) of a sample or of the last 4 seconds of a live sound; many
 * together make a cloud. The sample is kept in the patch (the module's patch storage folder), as in JX-SMPL.
 */

#include "JXMPWidget.hpp"
#include "dsp/Grains.hpp"
#include "dsp/SampleDecode.hpp"
#include "dsp/SampleFile.hpp"

#include <atomic>
#include <mutex>

namespace {

namespace sm = jxmp::sampler;
const NVGcolor kPink = nvgRGB(0xff, 0x86, 0xc8);

struct Grn : engine::Module {
	enum ParamIds { POSITION_PARAM, SIZE_PARAM, DENSITY_PARAM, SPRAY_PARAM, PITCH_PARAM, DETUNE_PARAM, REVERSE_PARAM, WIDTH_PARAM, FREEZE_PARAM, TEST_PARAM, MIX_PARAM, NUM_PARAMS };
	enum InputIds { VOCT_INPUT, GATE_INPUT, IN_L_INPUT, IN_R_INPUT, POSITION_INPUT, SIZE_INPUT, DENSITY_INPUT, SPRAY_INPUT, PITCH_INPUT, WIDTH_INPUT, FREEZE_INPUT, MIX_INPUT, NUM_INPUTS };
	enum OutputIds { OUT_L_OUTPUT, OUT_R_OUTPUT, NUM_OUTPUTS };
	enum LightIds { FREEZE_LIGHT, TEST_LIGHT, NUM_LIGHTS };

	jxmp::grains::Cloud cloud;
	std::atomic<float> showPosition{0.4f}, showSpray{0.f};
	std::atomic<bool> showFrozen{false};

	// A new sample on its way to the audio thread
	std::mutex pendingMutex;
	std::shared_ptr<const sm::SampleData> pending;
	std::atomic<bool> hasPending{false};
	// UI thread: the sample shown; the replaced ones wait here until the audio thread has let go of them
	std::shared_ptr<const sm::SampleData> data;
	std::vector<std::shared_ptr<const sm::SampleData>> retired;
	std::string name, message;
	double messageTime = 0.0;
	float peaks[jxmp::grains::Cloud::kBins] = {};

	Grn() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(POSITION_PARAM, 0.f, 1.f, 0.4f, "Position", "%", 0.f, 100.f)->description = "Where the grains are taken from. Live sound: 100 % = now, 0 % = 4 seconds ago.";
		configParam(SIZE_PARAM, 0.f, 1.f, 0.6f, "Size", " ms", 100.f, 10.f)->description = "How long one grain is.";
		configParam(DENSITY_PARAM, 0.f, 1.f, 0.65f, "Density", " grains/s", 100.f, 1.f)->description = "How many grains start in a second.";
		configParam(SPRAY_PARAM, 0.f, 1.f, 0.1f, "Spray", "%", 0.f, 100.f)->description = "Scatters the grains around the position.";
		configParam(PITCH_PARAM, -24.f, 24.f, 0.f, "Pitch", " semitones")->description = "Turn or type a value; the length of the sound does not change.";
		configParam(DETUNE_PARAM, 0.f, 1.f, 0.f, "Detune", " cents", 0.f, 100.f)->description = "Each grain is up to this much off, up or down. 0 = exactly in tune.";
		configParam(REVERSE_PARAM, 0.f, 1.f, 0.f, "Reverse", "%", 0.f, 100.f)->description = "How many of the grains play backwards.";
		configParam(WIDTH_PARAM, 0.f, 1.f, 0.7f, "Width", "%", 0.f, 100.f)->description = "Spreads the grains between left and right.";
		configSwitch(FREEZE_PARAM, 0.f, 1.f, 0.f, "Freeze", {"Off", "The live sound is held"});
		configButton(TEST_PARAM, "Play (while held)");
		configParam(MIX_PARAM, 0.f, 1.f, 1.f, "Mix", "%", 0.f, 100.f)->description = "The input to the grains.";
		configInput(VOCT_INPUT, "V/OCT")->description = "Pitch, 1 V per octave; 0 V (C4) = as recorded. New grains take it.";
		configInput(GATE_INPUT, "Gate")->description = "Grains start while it is high. Unpatched: always.";
		configInput(IN_L_INPUT, "In L")->description = "Live sound: a cable here is used instead of the sample. A polyphonic cable is summed.";
		configInput(IN_R_INPUT, "In R")->description = "Right side; unpatched, the left input is used.";
		configInput(POSITION_INPUT, "Position CV")->description = "Adds to POSITION, 10 % per volt.";
		configInput(SIZE_INPUT, "Size CV")->description = "Adds to SIZE, 10 % of the knob per volt.";
		configInput(DENSITY_INPUT, "Density CV")->description = "Adds to DENSITY, 10 % of the knob per volt.";
		configInput(SPRAY_INPUT, "Spray CV")->description = "Adds to SPRAY, 10 % per volt.";
		configInput(PITCH_INPUT, "Pitch CV")->description = "Adds to PITCH, 1 semitone per volt.";
		configInput(WIDTH_INPUT, "Width CV")->description = "Adds to WIDTH, 10 % per volt.";
		configInput(FREEZE_INPUT, "Freeze")->description = "Holds the live sound while it is high, as the button.";
		configInput(MIX_INPUT, "Mix CV")->description = "Adds to MIX, 10 % per volt.";
		configOutput(OUT_L_OUTPUT, "Out L")->description = "The grains, mixed with the input by MIX (left).";
		configOutput(OUT_R_OUTPUT, "Out R")->description = "The grains, mixed with the input by MIX (right).";
		configBypass(IN_L_INPUT, OUT_L_OUTPUT);
		configBypass(IN_R_INPUT, OUT_R_OUTPUT);
		cloud.setSampleRate(48000.f);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		cloud.setSampleRate(e.sampleRate);
	}

	float value(int param, int input) {
		return math::clamp(params[param].getValue() + inputs[input].getVoltage() * 0.1f, 0.f, 1.f);
	}

	void process(const ProcessArgs& args) override {
		if (hasPending.load(std::memory_order_acquire)) {
			std::unique_lock<std::mutex> lock(pendingMutex, std::try_to_lock);
			if (lock.owns_lock()) {
				cloud.setSample(pending);
				pending.reset();  // the UI side still holds it: never freed here
				hasPending.store(false, std::memory_order_release);
			}
		}
		jxmp::grains::Settings& s = settings;
		s.position = value(POSITION_PARAM, POSITION_INPUT);
		s.spray = value(SPRAY_PARAM, SPRAY_INPUT);
		s.width = value(WIDTH_PARAM, WIDTH_INPUT);
		const float size = value(SIZE_PARAM, SIZE_INPUT), density = value(DENSITY_PARAM, DENSITY_INPUT);
		if (size != seenSize) {
			seenSize = size;
			s.size = 0.01f * std::pow(100.f, size);
		}
		if (density != seenDensity) {
			seenDensity = density;
			s.density = std::pow(100.f, density);
		}
		s.pitch = params[PITCH_PARAM].getValue() + inputs[PITCH_INPUT].getVoltage() + 12.f * inputs[VOCT_INPUT].getVoltage();
		s.detune = params[DETUNE_PARAM].getValue();
		s.reverse = params[REVERSE_PARAM].getValue();
		freezeGate.process(inputs[FREEZE_INPUT].getVoltage(), 0.1f, 1.f);
		s.freeze = params[FREEZE_PARAM].getValue() > 0.5f || freezeGate.isHigh();
		gate.process(inputs[GATE_INPUT].getVoltage(), 0.1f, 1.f);
		const bool test = params[TEST_PARAM].getValue() > 0.f;
		const bool on = test || gate.isHigh() || !inputs[GATE_INPUT].isConnected();

		const float inL = inputs[IN_L_INPUT].getVoltageSum();
		const float inR = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltageSum() : inL;
		// A held sound stays when its cable is pulled out
		const bool patched = inputs[IN_L_INPUT].isConnected() || inputs[IN_R_INPUT].isConnected() || (s.freeze && wasLive);
		wasLive = patched;
		float l, r;
		cloud.process(inL, inR, patched, on, s, &l, &r);
		const float mix = value(MIX_PARAM, MIX_INPUT);
		smoothMix += (mix - smoothMix) * std::min(1.f, 200.f * args.sampleTime);
		outputs[OUT_L_OUTPUT].setVoltage(dry(inL) * (1.f - smoothMix) + l * smoothMix);
		outputs[OUT_R_OUTPUT].setVoltage(dry(inR) * (1.f - smoothMix) + r * smoothMix);
		lights[FREEZE_LIGHT].setBrightness(s.freeze ? 1.f : 0.f);
		lights[TEST_LIGHT].setBrightness(test ? 1.f : 0.f);
		showPosition.store(s.position, std::memory_order_relaxed);
		showSpray.store(s.spray, std::memory_order_relaxed);
		showFrozen.store(s.freeze, std::memory_order_relaxed);
	}

	// ---- UI thread ----

	void say(const std::string& text) {
		message = text;
		messageTime = system::getTime();
	}

	std::string file() { return system::join(getPatchStorageDirectory(), "sample.wav"); }

	/** Puts a sample (or none) in, for the display and for the audio thread */
	void install(std::shared_ptr<const sm::SampleData> d, const std::string& title) {
		retired.erase(std::remove_if(retired.begin(), retired.end(), [](const std::shared_ptr<const sm::SampleData>& p) { return p.use_count() == 1; }), retired.end());
		if (data)
			retired.push_back(data);
		data = d;
		name = d ? title : "";
		const size_t bins = jxmp::grains::Cloud::kBins, n = d ? d->frames() : 0;
		float top = 1e-6f;
		for (size_t b = 0; b < bins; ++b) {
			peaks[b] = 0.f;
			for (size_t k = b * n / bins; k < std::max((b + 1) * n / bins, b * n / bins + 1) && k < n; ++k)
				peaks[b] = std::max(peaks[b], std::max(std::fabs(d->l[k]), d->stereo && k < d->r.size() ? std::fabs(d->r[k]) : 0.f));
			top = std::max(top, peaks[b]);
		}
		for (size_t b = 0; b < bins; ++b)
			peaks[b] /= top;
		std::lock_guard<std::mutex> lock(pendingMutex);
		pending = d;
		hasPending.store(true, std::memory_order_release);
	}

	/** Also keeps it in the patch, as a 32-bit float WAV */
	void replace(std::shared_ptr<const sm::SampleData> d, const std::string& title) {
		install(d, title);
		if (!d)
			return;  // the file stays until the patch is saved, so Undo can bring it back
		try {
			system::writeFile(system::join(createPatchStorageDirectory(), "sample.wav"), sm::encodeWav(*d));
		}
		catch (std::exception& e) {
			WARN("JX-GRN: cannot save the sample into the patch: %s", e.what());
		}
	}

	std::shared_ptr<const sm::SampleData> decode(const std::string& path) {
		auto d = std::make_shared<sm::SampleData>();
		std::string error = "CANNOT READ FILE";
		bool cut = false;
		try {
			const std::vector<uint8_t> bytes = system::readFile(path);
			if (sm::decodeAudio(bytes.data(), bytes.size(), *d, error, cut)) {
				say(cut ? "CUT TO 60 S" : "");
				return d;
			}
		}
		catch (std::exception&) {
		}
		say(error);
		return nullptr;
	}

	void onAdd(const AddEvent& e) override {
		Module::onAdd(e);
		if (system::isFile(file())) {
			const std::string title = name.empty() ? "SAMPLE" : name;
			if (auto d = decode(file()))
				install(d, title);
		}
		else if (!name.empty())
			say("SAMPLE MISSING");
	}

	void onSave(const SaveEvent& e) override {
		Module::onSave(e);
		if (!data) {
			try {
				system::remove(file());
			}
			catch (std::exception&) {
			}
		}
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		install(nullptr, "");
	}

	json_t* dataToJson() override {
		json_t* const root = json_object();
		json_object_set_new(root, "sample", json_string(name.c_str()));
		return root;
	}

	void dataFromJson(json_t* root) override {
		if (const char* const s = json_string_value(json_object_get(root, "sample")))
			name = s;
	}

private:
	jxmp::grains::Settings settings;
	dsp::SchmittTrigger gate, freezeGate;
	float seenSize = -1.f, seenDensity = -1.f, smoothMix = 1.f;
	bool wasLive = false;

	static float dry(float v) { return std::isfinite(v) ? math::clamp(v, -12.f, 12.f) : 0.f; }
};

struct GrnSwap : history::ModuleAction {
	std::shared_ptr<const sm::SampleData> before, after;
	std::string nameBefore, nameAfter;
	void apply(const std::shared_ptr<const sm::SampleData>& d, const std::string& title) {
		if (Grn* const m = dynamic_cast<Grn*>(APP->engine->getModule(moduleId)))
			m->replace(d, title);
	}
	void undo() override { apply(before, nameBefore); }
	void redo() override { apply(after, nameAfter); }
};

void change(Grn* m, std::shared_ptr<const sm::SampleData> d, const std::string& title, const char* what) {
	GrnSwap* const h = new GrnSwap;
	h->name = what;
	h->moduleId = m->id;
	h->before = m->data;
	h->nameBefore = m->name;
	h->after = d;
	h->nameAfter = title;
	m->replace(d, title);
	APP->history->push(h);
}

void loadFile(Grn* m, const std::string& path) {
	if (auto d = m->decode(path))
		change(m, d, string::uppercase(system::getStem(path)).substr(0, 24), "JX-GRN load");
}

void openDialog(Grn* m) {
	const int64_t id = m->id;
	async_dialog_filebrowser(false, nullptr, nullptr, "Load a sample (WAV, FLAC, MP3, OGG)", [id](char* path) {
		if (!path)
			return;
		const std::string p = path;
		std::free(path);
		if (Grn* const mm = dynamic_cast<Grn*>(APP->engine->getModule(id)))  // it may be gone by now
			loadFile(mm, p);
	});
}

/** The sound and, over it, every grain as the bell it fades with: above the line how loud it is on the left, below on
 * the right. Click or drag sets the position. */
struct GrnWindow : widget::OpaqueWidget {
	Grn* module = nullptr;
	float oldValue = 0.f;

	static constexpr float kPad = 8.f;
	float x(float t) const { return kPad + (box.size.x - 2 * kPad) * t; }

	void setPosition(float mouseX) {
		if (module)
			module->params[Grn::POSITION_PARAM].setValue(math::clamp((mouseX - kPad) / (box.size.x - 2 * kPad), 0.f, 1.f));
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (module && e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			oldValue = module->params[Grn::POSITION_PARAM].getValue();
			mouse = e.pos.x;
			setPosition(mouse);
			e.consume(this);
		}
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		mouse += e.mouseDelta.x / getAbsoluteZoom();
		setPosition(mouse);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (!module || e.button != GLFW_MOUSE_BUTTON_LEFT || module->params[Grn::POSITION_PARAM].getValue() == oldValue)
			return;
		history::ParamChange* const h = new history::ParamChange;
		h->name = "move JX-GRN position";
		h->moduleId = module->id;
		h->paramId = Grn::POSITION_PARAM;
		h->oldValue = oldValue;
		h->newValue = module->params[Grn::POSITION_PARAM].getValue();
		APP->history->push(h);
	}

	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1)
			drawLit(args.vg);
		OpaqueWidget::drawLayer(args, layer);
	}

	void draw(const DrawArgs& args) override {
		jxmp::style::vfdWindow(args.vg, box.size, kPink);
		OpaqueWidget::draw(args);
	}

private:
	float mouse = 0.f;

	/** One grain: a filled bell that glows towards its top, with a thin bright edge */
	void bell(NVGcontext* vg, float at, float half, float height, float loud) const {
		const float mid = box.size.y * 0.55f;
		for (int pass = 0; pass < 2; ++pass) {
			nvgBeginPath(vg);
			for (int k = 0; k <= 28; ++k) {
				const float px = x(at) + half * (k / 14.f - 1.f), py = mid - height * (0.5f - 0.5f * std::cos(k / 28.f * 2 * float(M_PI)));
				k ? nvgLineTo(vg, px, py) : nvgMoveTo(vg, px, py);
			}
			if (pass == 0) {
				nvgFillPaint(vg, nvgLinearGradient(vg, 0, mid - height, 0, mid, nvgRGBAf(1.f, 0.93f, 0.97f, 0.55f * loud), nvgRGBAf(1.f, 0.53f, 0.78f, 0.03f)));
				nvgFill(vg);
			}
			else {
				nvgStrokeWidth(vg, 0.8f);
				nvgStrokeColor(vg, nvgRGBAf(1.f, 0.89f, 0.95f, 0.25f + 0.65f * loud));
				nvgStroke(vg);
			}
		}
	}

	void drawLit(NVGcontext* vg) {
		namespace st = jxmp::style;
		const int bins = jxmp::grains::Cloud::kBins;
		const float w = box.size.x, h = box.size.y, mid = h * 0.55f, half = h * 0.33f, pad = st::vfdBezel(box.size);
		const bool live = module && module->cloud.shownLive.load();
		const bool any = !module || live || module->data;
		nvgSave(vg);
		nvgScissor(vg, pad, pad, w - 2 * pad, h - 2 * pad);
		const float position = module ? module->showPosition.load() : 0.42f, spray = module ? module->showSpray.load() : 0.3f;
		if (any) {
			// Where the grains may start
			const float glow = std::max(6.f, (w - 2 * kPad) * spray * 0.5f);
			for (int side = -1; side <= 1; side += 2) {
				const float a = x(position), b = a + side * glow;
				nvgBeginPath(vg);
				nvgRect(vg, std::min(a, b), pad, glow, h - 2 * pad);
				nvgFillPaint(vg, nvgLinearGradient(vg, a, 0, b, 0, nvgRGBAf(1.f, 0.53f, 0.78f, 0.2f), nvgRGBAf(1.f, 0.53f, 0.78f, 0.f)));
				nvgFill(vg);
			}
			// The wave, mirrored around the line
			float peak[jxmp::grains::Cloud::kBins];
			const int newest = live ? module->cloud.newestBin.load() : 0;
			for (int b = 0; b < bins; ++b) {
				if (!module) {
					const float t = b / (float) bins, q = std::fmod(t, 0.34f);
					peak[b] = std::exp(-q * 7.f) * (1.f - std::exp(-q * 90.f)) * (0.85f + 0.15f * std::sin(b * 1.9f));
				}
				else
					peak[b] = live ? std::min(1.f, module->cloud.liveBins[(newest + 1 + b) % bins].load() / 6.f) : module->peaks[b];
			}
			nvgBeginPath(vg);
			nvgMoveTo(vg, x(0.f), mid);
			for (int b = 0; b < bins; ++b)
				nvgLineTo(vg, x((b + 0.5f) / bins), mid - half * peak[b]);
			nvgLineTo(vg, x(1.f), mid);
			for (int b = bins - 1; b >= 0; --b)
				nvgLineTo(vg, x((b + 0.5f) / bins), mid + half * peak[b]);
			nvgClosePath(vg);
			nvgFillPaint(vg, nvgLinearGradient(vg, 0, mid - half, 0, mid + half, nvgRGBAf(1.f, 0.53f, 0.78f, 0.45f), nvgRGBAf(1.f, 0.53f, 0.78f, 0.2f)));
			nvgFill(vg);
			nvgBeginPath(vg);
			nvgRect(vg, x(0.f), mid - 0.3f, x(1.f) - x(0.f), 0.6f);
			nvgFillColor(vg, nvgRGBAf(1.f, 0.53f, 0.78f, 0.6f));
			nvgFill(vg);
		}
		// The grains
		auto pair = [&](float at, float span, float l, float r) {
			const float wide = math::clamp(span * 0.5f * (w - 2 * kPad), 9.f, 24.f);
			bell(vg, at, wide, half * 1.15f * std::min(l, 1.2f), std::min(1.f, l));
			bell(vg, at, wide, -half * 1.15f * std::min(r, 1.2f), std::min(1.f, r));
		};
		int count = 0;
		if (!module) {
			const float demo[6][3] = {{-0.12f, 0.35f, 0.6f}, {-0.07f, 0.85f, 0.4f}, {-0.03f, 0.5f, 0.95f}, {0.02f, 1.f, 0.55f}, {0.07f, 0.65f, 0.8f}, {0.12f, 0.4f, 0.3f}};
			for (const auto& d : demo)
				pair(position + d[0], 0.08f, d[1], d[2]);
			count = 6;
		}
		else {
			count = module->cloud.shownCount.load();
			for (const auto& g : module->cloud.shown)
				if (g.span.load() > 0.f)
					pair(g.at.load(), g.span.load(), g.left.load(), g.right.load());
		}
		if (any) {
			nvgBeginPath(vg);
			nvgRect(vg, x(position) - 0.35f, pad + 11.f, 0.7f, h - 2 * pad - 15.f);
			nvgFillColor(vg, nvgTransRGBAf(st::vfdTint(kPink), 0.6f));
			nvgFill(vg);
			nvgBeginPath(vg);
			nvgMoveTo(vg, x(position), h - pad - 6.f);
			nvgLineTo(vg, x(position) - 3.4f, h - pad - 0.5f);
			nvgLineTo(vg, x(position) + 3.4f, h - pad - 0.5f);
			nvgClosePath(vg);
			nvgFillColor(vg, st::vfdTint(kPink));
			nvgFill(vg);
		}
		else
			st::vfdText(vg, math::Vec(w / 2, h / 2 + 3.f), "LOAD A SAMPLE OR PATCH IN L", 9.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, st::vfdTint(kPink));
		std::string title = !module ? "HARP" : live ? (module->showFrozen.load() ? "LIVE  FROZEN" : "LIVE") : module->name;
		if (module && !module->message.empty() && system::getTime() - module->messageTime < 3.0)
			title = module->message;
		st::vfdText(vg, math::Vec(kPad, pad + 7.f), title, 8.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, st::vfdTint(kPink));
		if (any)
			st::vfdText(vg, math::Vec(w - kPad, pad + 7.f), string::f(count == 1 ? "%d GRAIN" : "%d GRAINS", count), 8.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, st::vfdTint(kPink));
		nvgRestore(vg);
		st::vfdGlare(vg, box.size);
	}
};

/** Looks like the other two, but is no parameter: nothing except a click may open a file dialog */
struct LoadButton : app::SvgButton {
	Grn* module = nullptr;
	LoadButton() {
		addFrame(Svg::load(asset::system("res/ComponentLibrary/VCVBezel.svg")));
	}
	void onAction(const ActionEvent& e) override {
		if (module)
			openDialog(module);
	}
};

struct GrnWidget : JXMPModuleWidget {
	GrnWidget(Grn* const module) {
		namespace st = jxmp::style;
		setup(module, "JX-GRN", kPink, 20);
		styled();
		const float xs[4] = {14.f, 38.f, 62.5f, 87.f}, size = 7.5f;
		const std::vector<st::Mark> percent = {{0.f, "0"}, {0.25f, ""}, {0.5f, ""}, {0.75f, ""}, {1.f, "100"}};

		section(4.f, 20.5f, 93.6f, 30.f, "SOURCE");
		GrnWindow* const window = new GrnWindow;
		window->module = module;
		window->box = math::Rect(mm2px(math::Vec(5.5f, 24.f)), mm2px(math::Vec(90.6f, 25.5f)));
		addChild(window);

		section(4.f, 53.f, 93.6f, 25.f, "GRAINS");
		const char* const top[4] = {"POSITION", "SIZE", "DENSITY", "SPRAY"};
		for (int k = 0; k < 4; ++k)
			label(math::Vec(xs[k], 57.f), top[k], size);
		knob(math::Vec(xs[0], 68.f), Grn::POSITION_PARAM, 12.f, st::CAP_MAIN, 0.f, 1.f, percent);
		knob(math::Vec(xs[1], 68.f), Grn::SIZE_PARAM, 12.f, st::CAP_MAIN, 0.f, 1.f, {{0.f, "10ms"}, {0.25f, ""}, {0.5f, ""}, {0.75f, ""}, {1.f, "1s"}});
		knob(math::Vec(xs[2], 68.f), Grn::DENSITY_PARAM, 9.f, st::CAP_WHITE, 0.f, 1.f, {{0.f, "1"}, {0.25f, ""}, {0.5f, "10"}, {0.75f, ""}, {1.f, "100"}});
		knob(math::Vec(xs[3], 68.f), Grn::SPRAY_PARAM, 9.f, st::CAP_WHITE, 0.f, 1.f, percent);

		section(4.f, 80.f, 93.6f, 20.f, "PITCH · SPACE");
		const char* const low[4] = {"PITCH", "DETUNE", "REVERSE", "WIDTH"};
		for (int k = 0; k < 4; ++k)
			label(math::Vec(xs[k], 84.f), low[k], size);
		knob(math::Vec(xs[0], 92.5f), Grn::PITCH_PARAM, 8.f, st::CAP_WHITE, -24.f, 24.f, {{-24.f, "-24"}, {-12.f, ""}, {0.f, ""}, {12.f, ""}, {24.f, "+24"}});
		knob(math::Vec(xs[1], 92.5f), Grn::DETUNE_PARAM, 8.f, st::CAP_WHITE, 0.f, 1.f, percent);
		knob(math::Vec(xs[2], 92.5f), Grn::REVERSE_PARAM, 8.f, st::CAP_WHITE, 0.f, 1.f, percent);
		knob(math::Vec(xs[3], 92.5f), Grn::WIDTH_PARAM, 8.f, st::CAP_WHITE, 0.f, 1.f, percent);

		section(4.f, 102.f, 93.6f, 16.f, "PLAY");
		const char* const play[4] = {"LOAD", "FREEZE", "TEST", "MIX"};
		for (int k = 0; k < 4; ++k)
			label(math::Vec(xs[k], 105.f), play[k], size);
		LoadButton* const load = createWidgetCentered<LoadButton>(mm2px(math::Vec(xs[0], 111.7f)));
		load->module = module;
		addChild(load);
		addParam(createLightParamCentered<VCVLightBezelLatch<RedLight>>(mm2px(math::Vec(xs[1], 111.7f)), module, Grn::FREEZE_PARAM, Grn::FREEZE_LIGHT));
		addParam(createLightParamCentered<VCVLightBezel<WhiteLight>>(mm2px(math::Vec(xs[2], 111.7f)), module, Grn::TEST_PARAM, Grn::TEST_LIGHT));
		knob(math::Vec(xs[3], 111.5f), Grn::MIX_PARAM, 7.f, st::CAP_GREY, 0.f, 1.f, {{0.f, "DRY"}, {0.5f, ""}, {1.f, "100"}});

		// Back: sockets
		for (int i = 0; i < 4; ++i) {
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(14.f, 38.f + i * 22.f)), module, Grn::VOCT_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(36.f, 38.f + i * 22.f)), module, Grn::POSITION_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(58.f, 38.f + i * 22.f)), module, Grn::PITCH_INPUT + i));
		}
		addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(86.f, 38.f)), module, Grn::OUT_L_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(86.f, 60.f)), module, Grn::OUT_R_OUTPUT));
	}

	void onPathDrop(const PathDropEvent& e) override {
		Grn* const m = dynamic_cast<Grn*>(module);
		if (!m || e.paths.empty())
			return JXMPModuleWidget::onPathDrop(e);
		loadFile(m, e.paths[0]);
		e.consume(this);
	}

	void appendContextMenu(ui::Menu* menu) override {
		JXMPModuleWidget::appendContextMenu(menu);
		Grn* const m = dynamic_cast<Grn*>(module);
		if (!m)
			return;
		menu->addChild(new ui::MenuSeparator);
		menu->addChild(createMenuItem("Load a sample…", "", [m]() { openDialog(m); }));
		menu->addChild(createMenuItem("Clear the sample", "", [m]() { change(m, nullptr, "", "JX-GRN clear"); }, !m->data));
	}
};

} // namespace

Model* modelJXMPGrains = createModel<Grn, GrnWidget>("Grains");
