/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-MACRO: eight big knobs, each moves up to four knobs of other modules, every one over its own range. Click a name
 * to name the macro, assign knobs and set their ranges. The knobs are held with the engine's ParamHandle, as in the
 * MIDI map: one knob can have one hand on it.
 */

#include <patchcore/MapRange.hpp>
#include "JXMPWidget.hpp"
#include "dsp/Macro.hpp"

#include <atomic>
#include <memory>

namespace {

constexpr int kMacros = 8, kKnobs = 4;
const NVGcolor kCream = nvgRGB(0xef, 0xe3, 0xc2);

struct Macro : engine::Module {
	enum ParamIds { ENUMS(MACRO_PARAM, kMacros), NUM_PARAMS };
	enum InputIds { ENUMS(CV_INPUT, kMacros), NUM_INPUTS };
	enum OutputIds { ENUMS(OUT_OUTPUT, kMacros), NUM_OUTPUTS };
	enum LightIds { NUM_LIGHTS };

	struct Map {
		engine::ParamHandle handle;
		std::atomic<float> lo{0.f}, hi{1.f};
	};
	Map maps[kMacros][kKnobs];
	std::atomic<bool> again[kMacros];
	// UI thread
	std::string names[kMacros];
	int learning = -1;

	Macro() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		for (int m = 0; m < kMacros; ++m) {
			configParam(MACRO_PARAM + m, 0.f, 1.f, 0.f, string::f("Macro %d", m + 1), "%", 0.f, 100.f)->description = "Moves the knobs assigned to it. Click the name above to assign them.";
			configInput(CV_INPUT + m, string::f("CV %d", m + 1))->description = "Adds to the macro, 10 % per volt.";
			configOutput(OUT_OUTPUT + m, string::f("Out %d", m + 1))->description = "Where the macro is: 0..10 V.";
			again[m] = false;
			for (Map& k : maps[m]) {
				k.handle.color = kCream;
				APP->engine->addParamHandle(&k.handle);
				rack::patchcore::setMapRange(&k.handle, {&k.lo, &k.hi});
			}
		}
		divider.setDivision(16);
	}

	~Macro() {
		for (auto& row : maps)
			for (Map& k : row) {
				rack::patchcore::clearMapRange(&k.handle);
				APP->engine->removeParamHandle(&k.handle);
			}
	}

	void process(const ProcessArgs&) override {
		if (!divider.process())
			return;
		for (int m = 0; m < kMacros; ++m) {
			const float at = jxmp::macro::position(params[MACRO_PARAM + m].getValue(), inputs[CV_INPUT + m].getVoltageSum());
			outputs[OUT_OUTPUT + m].setVoltage(10.f * at);
			if (again[m].exchange(false))
				mover[m].again();
			if (!mover[m].moved(at))
				continue;
			for (Map& k : maps[m])
				if (engine::ParamQuantity* const q = quantity(k))
					q->setValue(jxmp::macro::target(at, k.lo, k.hi, q->getMinValue(), q->getMaxValue()));
		}
	}

	/** The knob a map holds, or null (none, its module is gone, or it has no range) */
	static engine::ParamQuantity* quantity(const Map& k) {
		engine::Module* const other = k.handle.module;
		if (!other || k.handle.paramId < 0 || k.handle.paramId >= (int) other->paramQuantities.size())
			return nullptr;
		engine::ParamQuantity* const q = other->paramQuantities[k.handle.paramId];
		return q && q->isBounded() ? q : nullptr;
	}

	// ---- UI thread ----

	int count(int m) const {
		int n = 0;
		for (const Map& k : maps[m])
			n += k.handle.moduleId >= 0;
		return n;
	}

	void assign(int m, int64_t moduleId, int paramId) {
		for (Map& k : maps[m])
			if (k.handle.moduleId == moduleId && k.handle.paramId == paramId)
				return;  // it is there already
		for (Map& k : maps[m]) {
			if (k.handle.moduleId >= 0)
				continue;
			k.lo = 0.f;
			k.hi = 1.f;
			APP->engine->updateParamHandle(&k.handle, moduleId, paramId, true);
			if (names[m].empty())
				if (engine::ParamQuantity* const q = quantity(k))
					names[m] = string::uppercase(q->getLabel()).substr(0, 14);
			break;
		}
		label(m);
	}

	void release(int m, int k) { APP->engine->updateParamHandle(&maps[m][k].handle, -1, 0, true); }

	/** The name a moved knob shows in its tooltip */
	void label(int m) {
		for (Map& k : maps[m])
			k.handle.text = names[m].empty() ? string::f("Macro %d", m + 1) : names[m];
	}

	void clear_NoLock() {
		learning = -1;
		for (int m = 0; m < kMacros; ++m) {
			names[m].clear();
			mover[m].reset();
			for (Map& k : maps[m]) {
				APP->engine->updateParamHandle_NoLock(&k.handle, -1, 0, true);
				k.lo = 0.f;
				k.hi = 1.f;
			}
		}
	}

	void onReset(const ResetEvent& e) override {
		clear_NoLock();  // the engine is locked here and in dataFromJson
		Module::onReset(e);
	}

	json_t* dataToJson() override {
		json_t* const root = json_object();
		json_t* const list = json_array();
		for (int m = 0; m < kMacros; ++m) {
			json_t* const o = json_object();
			json_object_set_new(o, "name", json_string(names[m].c_str()));
			json_t* const knobs = json_array();
			for (const Map& k : maps[m]) {
				if (k.handle.moduleId < 0)
					continue;
				json_t* const j = json_object();
				json_object_set_new(j, "moduleId", json_integer(k.handle.moduleId));
				json_object_set_new(j, "paramId", json_integer(k.handle.paramId));
				json_object_set_new(j, "min", json_real(k.lo));
				json_object_set_new(j, "max", json_real(k.hi));
				json_array_append_new(knobs, j);
			}
			json_object_set_new(o, "knobs", knobs);
			json_array_append_new(list, o);
		}
		json_object_set_new(root, "macros", list);
		return root;
	}

	void dataFromJson(json_t* root) override {
		clear_NoLock();
		json_t* const list = json_object_get(root, "macros");
		for (int m = 0; m < kMacros; ++m) {
			json_t* const o = json_array_get(list, m);
			if (const char* const s = json_string_value(json_object_get(o, "name")))
				names[m] = s;
			json_t* const knobs = json_object_get(o, "knobs");
			for (int k = 0; k < kKnobs; ++k) {
				json_t* const j = json_array_get(knobs, k);
				if (!json_is_integer(json_object_get(j, "moduleId")) || !json_is_integer(json_object_get(j, "paramId")))
					continue;
				maps[m][k].lo = jxmp::macro::unit((float) json_number_value(json_object_get(j, "min")));
				json_t* const hi = json_object_get(j, "max");
				maps[m][k].hi = hi ? jxmp::macro::unit((float) json_number_value(hi)) : 1.f;
				// Not taken away from another hand (a copy of this module)
				APP->engine->updateParamHandle_NoLock(&maps[m][k].handle, json_integer_value(json_object_get(j, "moduleId")),
				                                      (int) json_integer_value(json_object_get(j, "paramId")), false);
			}
			label(m);
		}
	}

private:
	jxmp::macro::Mover mover[kMacros];
	dsp::ClockDivider divider;
};

/** One step of the undo history: the module before and after what happens while it lives */
struct Change {
	Macro* const module;
	const std::string name;
	json_t* const before;
	Change(Macro* const module, const std::string& name) : module(module), name(name), before(APP->engine->moduleToJson(module)) {}
	~Change() {
		json_t* const after = APP->engine->moduleToJson(module);
		if (json_equal(before, after)) {
			json_decref(before);
			json_decref(after);
			return;
		}
		history::ModuleChange* const h = new history::ModuleChange;
		h->name = name;
		h->moduleId = module->id;
		h->oldModuleJ = before;
		h->newModuleJ = after;
		APP->history->push(h);
	}
};

/** One end of a knob's range, shown in the knob's own unit */
struct RangeQuantity : Quantity {
	Macro* module;
	int m, k;
	bool top;
	RangeQuantity(Macro* module, int m, int k, bool top) : module(module), m(m), k(k), top(top) {}
	std::atomic<float>& value() { return top ? module->maps[m][k].hi : module->maps[m][k].lo; }
	void setValue(float v) override {
		value() = jxmp::macro::unit(v);
		module->again[m] = true;
	}
	float getValue() override { return value(); }
	float getDefaultValue() override { return top ? 1.f : 0.f; }
	float getDisplayValue() override { return getValue() * 100.f; }
	void setDisplayValue(float v) override { setValue(v / 100.f); }
	std::string getLabel() override { return top ? "Macro at 100 %" : "Macro at 0 %"; }
	std::string getUnit() override { return " %"; }
	int getDisplayPrecision() override { return 3; }
};

struct RangeSlider : ui::Slider {
	Macro* const module;
	std::unique_ptr<Change> change;
	RangeSlider(Macro* module, int m, int k, bool top) : module(module) {
		quantity = new RangeQuantity(module, m, k, top);
		box.size.x = 220.f;
	}
	~RangeSlider() {
		change.reset();
		delete quantity;
	}
	void onDragStart(const DragStartEvent& e) override {
		change.reset(new Change(module, "set macro range"));
		Slider::onDragStart(e);
	}
	void onDragEnd(const DragEndEvent& e) override {
		Slider::onDragEnd(e);
		change.reset();
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		const Change step(module, "reset macro range");
		Slider::onDoubleClick(e);
	}
};

struct NameChange : history::ModuleAction {
	int m;
	std::string before, after;
	void set(const std::string& to) {
		if (Macro* const module = dynamic_cast<Macro*>(APP->engine->getModule(moduleId))) {
			module->names[m] = to;
			module->label(m);
		}
	}
	void undo() override { set(before); }
	void redo() override { set(after); }
};

struct NameField : ui::TextField {
	Macro* module;
	int m;
	const int64_t id;
	const std::string before;
	bool ready = false;
	NameField(Macro* module, int m) : module(module), m(m), id(module->id), before(module->names[m]) {
		box.size.x = 220.f;
		placeholder = "Name";
		text = module->names[m];
		selectAll();
	}
	/** Takes the keyboard once the click that opened the menu is over (that one gives it to the clicked widget) */
	void step() override {
		if (!ready)
			APP->event->setSelectedWidget(this);
		ready = true;
		TextField::step();
	}
	/** The menu closes: all the typing is one step. The knobs have steps of their own. */
	~NameField() {
		if (!APP || !APP->engine || !APP->history || APP->engine->getModule(id) != module || module->names[m] == before)
			return;
		NameChange* const h = new NameChange;
		h->name = "name macro";
		h->moduleId = id;
		h->m = m;
		h->before = before;
		h->after = module->names[m];
		APP->history->push(h);
	}
	void onChange(const ChangeEvent& e) override {
		module->names[m] = string::uppercase(text).substr(0, 14);
		module->label(m);
	}
	void onSelectKey(const SelectKeyEvent& e) override {
		if (e.action == GLFW_PRESS && (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER)) {
			if (ui::MenuOverlay* const overlay = getAncestorOfType<ui::MenuOverlay>())
				overlay->requestDelete();
			e.consume(this);
			return;
		}
		TextField::onSelectKey(e);
	}
};

void openMenu(Macro* module, int m) {
	ui::Menu* const menu = createMenu();
	menu->addChild(createMenuLabel(string::f("Macro %d", m + 1)));
	menu->addChild(new NameField(module, m));
	menu->addChild(new ui::MenuSeparator);
	const bool full = module->count(m) == kKnobs;
	menu->addChild(createMenuItem(full ? "Four knobs are assigned" : "Assign a knob: click here, then the knob", "", [=]() {
		module->learning = m;
		APP->scene->rack->touchedParam = nullptr;
	}, full));
	for (int k = 0; k < kKnobs; ++k) {
		const Macro::Map& map = module->maps[m][k];
		if (map.handle.moduleId < 0)
			continue;
		engine::ParamQuantity* const q = Macro::quantity(map);
		const std::string title = q ? map.handle.module->model->name + ": " + q->getLabel() : std::string("(its module is gone)");
		menu->addChild(createSubmenuItem(title, "", [=](ui::Menu* sub) {
			sub->addChild(new RangeSlider(module, m, k, false));
			sub->addChild(new RangeSlider(module, m, k, true));
			sub->addChild(createMenuItem("Turn the range round", "", [=]() {
				const Change step(module, "turn macro range round");
				Macro::Map& t = module->maps[m][k];
				const float lo = t.lo;
				t.lo = t.hi.load();
				t.hi = lo;
				module->again[m] = true;
			}));
			sub->addChild(createMenuItem("Let the knob go", "", [=]() {
				const Change step(module, "let knob go");
				module->release(m, k);
			}));
		}));
	}
}

/** The name window with the four lamps under the knob; a click opens the menu */
struct MacroStrip : widget::OpaqueWidget {
	Macro* module = nullptr;
	int m = 0;
	float lampsY = 0.f;

	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (!module || e.action != GLFW_PRESS)
			return;
		if (module->learning == m)
			module->learning = -1;
		else
			openMenu(module, m);
		e.consume(this);
	}

	void draw(const DrawArgs& args) override {
		jxmp::style::vfdWindow(args.vg, box.size, kCream);
		OpaqueWidget::draw(args);
	}

	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1) {
			namespace st = jxmp::style;
			static const char* const demo[kMacros] = {"BRIGHTNESS", "BITE", "ATTACK", "SPACE", "MOVEMENT", "WIDTH", "DIRT", ""};
			static const int demoCount[kMacros] = {3, 2, 1, 3, 2, 2, 1, 0};
			NVGcontext* const vg = args.vg;
			const bool learn = module && module->learning == m;
			const int n = module ? module->count(m) : demoCount[m];
			std::string name = learn ? "TOUCH A KNOB" : module ? module->names[m] : demo[m];
			const bool empty = name.empty();
			if (empty)
				name = n ? string::f("MACRO %d", m + 1) : "ASSIGN";
			NVGcolor lit = learn ? st::vfdLit() : st::vfdTint(kCream);
			if (empty && !n)
				lit.a = 0.35f;
			else if (learn)
				lit.a = 0.6f + 0.4f * std::sin(system::getTime() * 6.0);
			float size = 8.f;
			if (std::shared_ptr<window::Font> f = st::font(st::FONT_LABEL)) {
				nvgFontFaceId(vg, f->handle);
				nvgFontSize(vg, size);
				nvgTextLetterSpacing(vg, 0.8f);
				float bounds[4];
				size = std::min(size, size * (box.size.x - 9.f) / std::max(1.f, nvgTextBounds(vg, 0, 0, name.c_str(), nullptr, bounds)));
			}
			st::vfdText(vg, box.size.div(2), name, size, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, lit);
			for (int k = 0; k < kKnobs; ++k) {
				const math::Vec c(box.size.x / 2 + (k - 1.5f) * 6.5f, lampsY);
				const bool held = module ? module->maps[m][k].handle.moduleId >= 0 : k < n;
				const bool there = !module || Macro::quantity(module->maps[m][k]);
				nvgBeginPath(vg);
				nvgCircle(vg, c.x, c.y, 1.7f);
				nvgFillColor(vg, !held ? nvgRGB(0x1d, 0x33, 0x22) : there ? nvgRGB(0x46, 0xe0, 0x6a) : nvgRGB(0xe0, 0x9a, 0x30));
				nvgFill(vg);
			}
		}
		OpaqueWidget::drawLayer(args, layer);
	}
};

struct MacroWidget : JXMPModuleWidget {
	MacroWidget(Macro* const module) {
		namespace st = jxmp::style;
		setup(module, "JX-MACRO", kCream, 18);
		styled();
		section(4.f, 20.5f, 83.44f, 44.f, "MACROS 1-4");
		section(4.f, 69.f, 83.44f, 44.f, "MACROS 5-8");
		for (int m = 0; m < kMacros; ++m) {
			const float x = 13.5f + 21.5f * (m % 4), y = m < 4 ? 24.5f : 73.f;
			MacroStrip* const strip = new MacroStrip;
			strip->module = module;
			strip->m = m;
			strip->box = math::Rect(mm2px(math::Vec(x - 9.6f, y)), mm2px(math::Vec(19.2f, 7.4f)));
			strip->lampsY = mm2px(37.f);
			addChild(strip);
			knob(math::Vec(x, y + 21.5f), Macro::MACRO_PARAM + m, 14.f, st::CAP_MAIN, 0.f, 1.f, {{0.f, "0"}, {0.25f, ""}, {0.5f, ""}, {0.75f, ""}, {1.f, "100"}});
			// Back: sockets
			const float by = 38.f + (m / 2) * 22.f;
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(13.5f + (m % 2) * 19.f, by)), module, Macro::CV_INPUT + m));
			addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(58.f + (m % 2) * 19.f, by)), module, Macro::OUT_OUTPUT + m));
		}
	}

	void step() override {
		JXMPModuleWidget::step();
		Macro* const m = static_cast<Macro*>(module);
		if (!m || m->learning < 0)
			return;
		app::ParamWidget* const touched = APP->scene->rack->touchedParam;
		if (!touched || !touched->module)
			return;
		APP->scene->rack->touchedParam = nullptr;
		if (touched->module == m)
			return;  // a macro does not move this module's own knobs
		const Change step(m, "assign knob to macro");
		m->assign(m->learning, touched->module->id, touched->paramId);
		m->learning = -1;
	}
};

} // namespace

Model* modelJXMPMacro = createModel<Macro, MacroWidget>("Macro");
