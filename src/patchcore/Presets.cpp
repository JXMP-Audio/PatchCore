/*
 * PatchCore frontend for DISTRHO Cardinal
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Preset browser (F5): the patches that come with PatchCore and the user's own, as cards with a picture of the rack.
 * A click opens one. Type to search, pick a category on the left, the star keeps favourites. Descriptions come from
 * patches/presets.json; the user's presets are the files in the "patches" folder of the user directory.
 */

#include "PatchCore.hpp"
#include "PresetLogic.hpp"

#include <algorithm>
#include <map>

#include <app/CableWidget.hpp>
#include <app/ModuleWidget.hpp>
#include <app/PortWidget.hpp>
#include <app/RackWidget.hpp>
#include <app/Scene.hpp>
#include <asset.hpp>
#include <context.hpp>
#include <helpers.hpp>
#include <patch.hpp>
#include <plugin.hpp>
#include <plugin/Model.hpp>
#include <string.hpp>
#include <system.hpp>
#include <ui/Menu.hpp>
#include <ui/MenuItem.hpp>
#include <ui/MenuSeparator.hpp>
#include <ui/TextField.hpp>
#include <widget/FramebufferWidget.hpp>
#include <widget/OpaqueWidget.hpp>
#include <window/Window.hpp>

#include "../AsyncDialog.hpp"
#include "../CardinalCommon.hpp"

namespace rack {
namespace asset {
std::string patchesPath();  // CardinalCommon.cpp
}
namespace patchcore {

namespace logic = ::patchcore_presets;

namespace {

constexpr float kSide = 160.f, kPad = 14.f, kHead = 54.f, kFoot = 66.f, kGap = 12.f, kName = 40.f;
constexpr int kColumns = 3;


/** patch.json of a .vcv: plain JSON or the packed form (a zstd archive, unpacked to a temporary folder). New reference. */
json_t* loadPatchJson(const std::string& path) {
	json_error_t error;
	if (json_t* const j = json_load_file(path.c_str(), 0, &error))
		return j;
	const std::string tmp = asset::user("preset-picture");
	json_t* j = nullptr;
	try {
		system::removeRecursively(tmp);
		system::createDirectories(tmp);
		system::unarchiveToDirectory(path, tmp);
		j = json_load_file(system::join(tmp, "patch.json").c_str(), 0, &error);
	}
	catch (std::exception& e) {
		WARN("PatchCore: no picture of %s: %s", path.c_str(), e.what());
	}
	system::removeRecursively(tmp);
	return j;
}


/** A picture of a patch: its modules' panels where they stand in the rack, with the cables of the front. Built from
widgets without modules, a few per frame; once drawn only the image is kept. */
struct RackPicture : widget::FramebufferWidget {
	struct Board : widget::Widget {
		struct Wire {
			math::Vec a, b;
			NVGcolor color;
		};
		std::vector<Wire> wires;
		void draw(const DrawArgs& args) override {
			nvgBeginPath(args.vg);
			nvgRect(args.vg, 0, 0, box.size.x, box.size.y);
			nvgFillColor(args.vg, nvgRGB(0x12, 0x13, 0x16));
			nvgFill(args.vg);
			Widget::draw(args);
			Widget::drawLayer(args, 1);  // displays and lamps
			nvgLineCap(args.vg, NVG_ROUND);
			for (const Wire& w : wires) {
				const float slack = 40.f + 0.25f * w.a.minus(w.b).norm();
				nvgBeginPath(args.vg);
				nvgMoveTo(args.vg, w.a.x, w.a.y);
				nvgQuadTo(args.vg, (w.a.x + w.b.x) / 2, std::max(w.a.y, w.b.y) + slack, w.b.x, w.b.y);
				nvgStrokeWidth(args.vg, 6.f);
				nvgStrokeColor(args.vg, color::alpha(w.color, 0.75f));
				nvgStroke(args.vg);
			}
		}
	};

	std::string path;
	json_t* patch = nullptr;
	Board* board = nullptr;
	std::map<int64_t, app::ModuleWidget*> panels;
	size_t next = 0;
	enum State { WAITING, BUILDING, BUILT, DONE, FAILED } state = WAITING;
	double lastUsed = 0.0;

	explicit RackPicture(const std::string& path) : path(path) { dirtyOnSubpixelChange = false; }
	~RackPicture() { json_decref(patch); }

	void step() override {}  // the panels stand still

	/** One module further. False when there is nothing left to do. */
	bool build() {
		if (state == WAITING) {
			patch = loadPatchJson(path);
			state = json_array_size(json_object_get(patch, "modules")) > 0 ? BUILDING : FAILED;
			if (state == BUILDING)
				addChild(board = new Board);
			return true;
		}
		if (state != BUILDING)
			return false;
		json_t* const modules = json_object_get(patch, "modules");
		if (next < json_array_size(modules)) {
			json_t* const j = json_array_get(modules, next++);
			try {
				app::ModuleWidget* const mw = plugin::modelFromJson(j)->createModuleWidget(NULL);
				json_t* const pos = json_object_get(j, "pos");
				mw->box.pos = math::Vec(json_number_value(json_array_get(pos, 0)), json_number_value(json_array_get(pos, 1))).mult(app::RACK_GRID_SIZE);
				if (!mw->box.size.isFinite() || !mw->box.pos.isFinite()) {
					delete mw;
					return true;
				}
				board->addChild(mw);
				mw->step();
				const FrontScope front;
				app::ModuleWidget_syncPatchCoreView(mw);
				panels[json_integer_value(json_object_get(j, "id"))] = mw;
			}
			catch (std::exception& e) {
				// A module that is not here leaves a gap
			}
			return true;
		}
		finish();
		return true;
	}

	void finish() {
		if (panels.empty()) {
			state = FAILED;
			return;
		}
		const math::Rect all = board->getChildrenBoundingBox();
		if (!all.size.isFinite() || all.size.x > 60000.f || all.size.y > 20000.f) {
			state = FAILED;
			return;
		}
		for (widget::Widget* const w : board->children)
			w->box.pos = w->box.pos.minus(all.pos);
		box.size = board->box.size = all.size;
		size_t i;
		json_t* c;
		json_array_foreach(json_object_get(patch, "cables"), i, c) {
			const auto out = panels.find(json_integer_value(json_object_get(c, "outputModuleId")));
			const auto in = panels.find(json_integer_value(json_object_get(c, "inputModuleId")));
			if (out == panels.end() || in == panels.end())
				continue;
			app::PortWidget* const a = out->second->getOutput((int) json_integer_value(json_object_get(c, "outputId")));
			app::PortWidget* const b = in->second->getInput((int) json_integer_value(json_object_get(c, "inputId")));
			if (!a || !b || !a->isVisible() || !b->isVisible())
				continue;
			const char* const color = json_string_value(json_object_get(c, "color"));
			board->wires.push_back({a->getRelativeOffset(a->box.size.div(2), board), b->getRelativeOffset(b->box.size.div(2), board),
			                        color ? color::fromHexString(color) : nvgRGB(0xc9, 0xb7, 0x0e)});
		}
		json_decref(patch);
		patch = nullptr;
		state = BUILT;
	}

	/** Draws it whole and centred into `r`; false while it is not ready */
	bool paste(const DrawArgs& args, const math::Rect r) {
		if (state != BUILT && state != DONE)
			return false;
		const float scale = std::min(std::min(r.size.x / box.size.x, r.size.y / box.size.y), 1.f);
		const math::Vec size = box.size.mult(scale), pos = r.pos.plus(r.size.minus(size).div(2)).round();
		if (state == BUILT) {
			nvgSave(args.vg);
			nvgTranslate(args.vg, pos.x, pos.y);
			nvgScale(args.vg, scale, scale);
			oversample = APP->window->pixelRatio < 2.f ? 2.f : 1.f;
			DrawArgs a = args;
			a.clipBox = math::Rect::inf();
			{
				const FrontScope front;
				draw(a);
			}
			nvgRestore(args.vg);
			if (dirty || getImageHandle() < 0)
				return false;  // not its turn in this frame
			// The image is enough from now on: hundreds of panels would eat memory
			state = DONE;
			panels.clear();
			board = nullptr;
			clearChildren();
			return true;
		}
		if (getImageHandle() < 0) {
			// The window went away and came back: once more from the start
			state = WAITING;
			next = 0;
			return false;
		}
		nvgBeginPath(args.vg);
		nvgRect(args.vg, pos.x, pos.y, size.x, size.y);
		nvgFillPaint(args.vg, nvgImagePattern(args.vg, pos.x, pos.y, size.x, size.y, 0.f, getImageHandle(), 1.f));
		nvgFill(args.vg);
		return true;
	}
};


struct PresetBrowser;

struct SearchField : ui::TextField {
	PresetBrowser* browser = nullptr;
	void onSelectKey(const SelectKeyEvent& e) override;
	void onChange(const ChangeEvent& e) override;
};

struct CategoryList : widget::OpaqueWidget {
	PresetBrowser* browser = nullptr;
	int hovered = -1;
	void draw(const DrawArgs& args) override;
	void onButton(const ButtonEvent& e) override;
	void onHover(const HoverEvent& e) override;
	void onLeave(const LeaveEvent& e) override { hovered = -1; }
};

struct CardGrid : widget::OpaqueWidget {
	PresetBrowser* browser = nullptr;
	float scroll = 0.f;
	float cardW() const { return (box.size.x - kGap * (kColumns - 1)) / kColumns; }
	float cardH() const { return cardW() * 0.56f + kName; }
	math::Rect card(int i) const {
		return math::Rect((i % kColumns) * (cardW() + kGap), (i / kColumns) * (cardH() + kGap) - scroll, cardW(), cardH());
	}
	math::Rect star(int i) const {
		const math::Rect r = card(i);
		return math::Rect(r.pos.x + r.size.x - 28.f, r.pos.y + r.size.y - kName, 28.f, kName);
	}
	int cardAt(math::Vec pos) const;
	void scrollTo(float y);
	void draw(const DrawArgs& args) override;
	void onButton(const ButtonEvent& e) override;
	void onHover(const HoverEvent& e) override;
	void onLeave(const LeaveEvent& e) override;
	void onHoverScroll(const HoverScrollEvent& e) override;
};

struct SaveButton : widget::OpaqueWidget {
	PresetBrowser* browser = nullptr;
	bool hovered = false;
	void draw(const DrawArgs& args) override;
	void onButton(const ButtonEvent& e) override;
	void onEnter(const EnterEvent& e) override { hovered = true; }
	void onLeave(const LeaveEvent& e) override { hovered = false; }
};


/** Covers the scene; the window is in the middle. A click outside closes it. */
struct PresetBrowser : widget::OpaqueWidget {
	widget::OpaqueWidget* panel;
	SearchField* field;
	CategoryList* side;
	CardGrid* grid;
	SaveButton* save;
	widget::Widget* store;  // the pictures: never shown itself, passes on when the window goes away

	std::vector<logic::Preset> presets;
	std::vector<std::string> categories;
	std::string category = logic::kAll;
	std::vector<int> shown;
	std::map<std::string, RackPicture*> pictures;
	int selected = -1, hovered = -1;
	bool wantsKeyboard = false;

	struct Store : widget::Widget {
		void step() override {}
	};

	PresetBrowser() {
		panel = new widget::OpaqueWidget;
		addChild(panel);
		field = new SearchField;
		field->browser = this;
		field->placeholder = "Search presets";
		panel->addChild(field);
		side = new CategoryList;
		side->browser = this;
		panel->addChild(side);
		grid = new CardGrid;
		grid->browser = this;
		panel->addChild(grid);
		save = new SaveButton;
		save->browser = this;
		panel->addChild(save);
		store = new Store;
		store->visible = false;
		addChild(store);
	}

	static std::string mineDir() { return asset::user("patches"); }

	void collect() {
		presets.clear();
		std::map<std::string, json_t*> about;
		json_error_t error;
		json_t* const root = json_load_file(system::join(asset::patchesPath(), "presets.json").c_str(), 0, &error);
		size_t i;
		json_t* j;
		json_array_foreach(root, i, j)
			if (const char* const file = json_string_value(json_object_get(j, "file")))
				about[file] = j;
		const auto text = [](json_t* o, const char* key) {
			const char* const s = json_string_value(json_object_get(o, key));
			return std::string(s ? s : "");
		};
		const auto add = [&](const std::string& path, const bool mine) {
			if (string::lowercase(system::getExtension(path)) != ".vcv")
				return;
			const std::string file = system::getFilename(path);
			logic::Preset p;
			p.path = path;
			p.mine = mine;
			p.key = (mine ? "mine/" : "") + file;
			if (mine) {
				p.name = system::getStem(path);
				p.category = logic::kMine;
			}
			else {
				logic::nameFromFile(system::getStem(path), p.author, p.name);
				p.category = logic::kExamples;
				const std::map<std::string, json_t*>::iterator it = about.find(file);
				if (it != about.end()) {
					p.name = text(it->second, "name");
					p.category = text(it->second, "category");
					p.text = text(it->second, "text");
					p.play = text(it->second, "play");
					p.manual = text(it->second, "manual");
				}
			}
			p.favourite = std::find(settings.favouritePresets.begin(), settings.favouritePresets.end(), p.key) != settings.favouritePresets.end();
			presets.push_back(p);
		};
		for (const bool mine : {false, true}) {
			const std::string dir = mine ? mineDir() : system::join(asset::patchesPath(), "examples");
			if (system::isDirectory(dir))
				for (const std::string& path : system::getEntries(dir))
					add(path, mine);
		}
		json_decref(root);
		// Ours, then the user's, then the examples of others; each by name
		const auto group = [](const logic::Preset& p) { return p.mine ? 1 : p.category == logic::kExamples ? 2 : 0; };
		std::sort(presets.begin(), presets.end(), [&](const logic::Preset& a, const logic::Preset& b) {
			return group(a) != group(b) ? group(a) < group(b) : logic::lower(a.name) < logic::lower(b.name);
		});
		categories = logic::categories(presets);
		if (std::find(categories.begin(), categories.end(), category) == categories.end())
			category = logic::kAll;
	}

	void refresh() {
		shown = logic::filter(presets, category, field->text);
		hovered = -1;
		selected = field->text.empty() || shown.empty() ? -1 : 0;
		grid->scroll = 0.f;
	}

	void select(int i) {
		selected = math::clamp(i, 0, (int) shown.size() - 1);
		hovered = -1;
		if (selected < 0)
			return;
		const math::Rect r = grid->card(selected);
		if (r.pos.y < 0.f)
			grid->scrollTo(grid->scroll + r.pos.y);
		else if (r.pos.y + r.size.y > grid->box.size.y)
			grid->scrollTo(grid->scroll + r.pos.y + r.size.y - grid->box.size.y);
	}

	const logic::Preset* current() const {
		const int i = hovered >= 0 ? hovered : selected;
		return i >= 0 && i < (int) shown.size() ? &presets[shown[i]] : nullptr;
	}

	void open(int i) {
		if (i < 0 || i >= (int) shown.size())
			return;
		const logic::Preset p = presets[shown[i]];
		hide();
		// One of ours opens untitled, so saving cannot overwrite it; one of the user's keeps its file
		patchUtils::loadPathDialog(p.path, !p.mine);
	}

	void toggleFavourite(int i) {
		logic::Preset& p = presets[shown[i]];
		p.favourite = !p.favourite;
		std::vector<std::string>& keys = settings.favouritePresets;
		keys.erase(std::remove(keys.begin(), keys.end(), p.key), keys.end());
		if (p.favourite)
			keys.push_back(p.key);
		saveSettings();
		if (category == logic::kFavourites) {
			const float scroll = grid->scroll;
			refresh();
			grid->scrollTo(scroll);
		}
	}

	void openMenu(int i) {
		const logic::Preset p = presets[shown[i]];
		ui::Menu* const menu = createMenu();
		menu->addChild(createMenuLabel(p.name));
		menu->addChild(createMenuItem("Open", "", [=]() { open(i); }));
		menu->addChild(createMenuItem(p.favourite ? "Remove from favourites" : "Add to favourites", "", [=]() { toggleFavourite(i); }));
		if (!p.manual.empty())
			menu->addChild(createMenuItem("Manual", "", [=]() {
				system::openBrowser("https://github.com/JXMP-Audio/PatchCore/blob/main/docs/manual/presets/" + p.manual);
			}));
		if (p.mine) {
			menu->addChild(createMenuItem("Open the folder", "", []() { system::openDirectory(mineDir()); }));
			menu->addChild(new ui::MenuSeparator);
			menu->addChild(createMenuItem("Delete...", "", [=]() {
				asyncDialog::create(("Delete the preset \"" + p.name + "\"? This cannot be undone.").c_str(), [=]() {
					system::remove(p.path);
					forget(p.path);
					collect();
					refresh();
				});
			}));
		}
	}

	/** The rack as it is now becomes one of the user's presets. The open patch keeps its own file and state. */
	void saveCurrent() {
		const std::string now = APP->patch->path.empty() ? "" : system::getStem(APP->patch->path);
		asyncDialog::textInput("Name of the preset", now.c_str(), [this](char* const typed) {
			if (typed == nullptr)
				return;
			const std::string name = logic::fileFromName(typed);
			std::free(typed);
			if (name.empty())
				return;
			system::createDirectories(mineDir());
			std::string path = system::join(mineDir(), name + ".vcv");
			for (int n = 2; system::exists(path); ++n)
				path = system::join(mineDir(), string::f("%s %d.vcv", name.c_str(), n));
			try {
				APP->patch->save(path);
			}
			catch (Exception& e) {
				asyncDialog::create(string::f("The preset could not be saved: %s", e.what()).c_str());
				return;
			}
			category = logic::kMine;
			field->setText("");
			collect();
			refresh();
		});
	}

	RackPicture* picture(const logic::Preset& p) {
		RackPicture*& pic = pictures[p.path];
		if (pic == nullptr) {
			pic = new RackPicture(p.path);
			store->addChild(pic);
		}
		pic->lastUsed = system::getTime();
		return pic;
	}

	void forget(const std::string& path) {
		const std::map<std::string, RackPicture*>::iterator it = pictures.find(path);
		if (it == pictures.end())
			return;
		store->removeChild(it->second);
		delete it->second;
		pictures.erase(it);
	}

	/** The panels are made here, between frames, for some milliseconds each time: the cards fill in one after another */
	void buildPictures() {
		const double start = system::getTime();
		for (int i = 0; i < (int) shown.size() && system::getTime() - start < 0.008; ++i) {
			const math::Rect r = grid->card(i);
			if (r.pos.y + r.size.y < 0.f || r.pos.y > grid->box.size.y)
				continue;
			RackPicture* const pic = picture(presets[shown[i]]);
			while (system::getTime() - start < 0.008 && pic->build()) {}
		}
		while (pictures.size() > 60) {
			std::map<std::string, RackPicture*>::iterator oldest = pictures.begin();
			for (std::map<std::string, RackPicture*>::iterator it = pictures.begin(); it != pictures.end(); ++it)
				if (it->second->lastUsed < oldest->second->lastUsed)
					oldest = it;
			forget(std::string(oldest->first));
		}
	}

	void layout() {
		if (parent)
			box.size = parent->box.size;
		const math::Vec size(std::min(980.f, box.size.x - 24.f), std::min(680.f, box.size.y - 24.f));
		panel->box = math::Rect(box.size.minus(size).div(2).round(), size.round());
		const math::Vec s = panel->box.size;
		field->box = math::Rect(kSide + kPad, 14.f, s.x - kSide - 2 * kPad, 28.f);
		side->box = math::Rect(0, kHead, kSide, s.y - kHead - 52.f);
		save->box = math::Rect(kPad, s.y - 42.f, kSide - kPad, 28.f);
		grid->box = math::Rect(kSide + kPad, kHead, s.x - kSide - 2 * kPad, s.y - kHead - kFoot);
		grid->scrollTo(grid->scroll);
	}

	void onShow(const ShowEvent& e) override {
		OpaqueWidget::onShow(e);
		collect();
		// The user's own may have been saved over since: their pictures are made again
		for (const logic::Preset& p : presets)
			if (p.mine)
				forget(p.path);
		field->setText("");
		layout();
		refresh();
		wantsKeyboard = true;
	}

	// The hidden search field must not keep the keyboard
	void onHide(const HideEvent& e) override {
		if (APP->event->getSelectedWidget() == field)
			APP->event->setSelectedWidget(nullptr);
		OpaqueWidget::onHide(e);
	}

	void step() override {
		if (!visible)
			return;
		layout();
		// Only now: the click that opened the window gives the keyboard to the clicked button
		if (wantsKeyboard)
			APP->event->setSelectedWidget(field);
		wantsKeyboard = false;
		buildPictures();
		OpaqueWidget::step();
	}

	void draw(const DrawArgs& args) override {
		const Theme& t = theme();
		NVGcontext* const vg = args.vg;
		nvgBeginPath(vg);
		nvgRect(vg, 0, 0, box.size.x, box.size.y);
		nvgFillColor(vg, nvgRGBAf(0, 0, 0, 0.5f));
		nvgFill(vg);
		const math::Rect r = panel->box;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, RECT_ARGS(r), 8.f);
		nvgFillColor(vg, t.chrome1);
		nvgFill(vg);
		nvgStrokeWidth(vg, 1.f);
		nvgStrokeColor(vg, t.line);
		nvgStroke(vg);
		draw::text(vg, labelFont(), 15.f, t.text, r.pos.plus(math::Vec(kPad + 4.f, 28.f)), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, "PRESETS", 2.f);
		nvgBeginPath(vg);
		nvgMoveTo(vg, r.pos.x + kSide + kPad, r.pos.y + r.size.y - kFoot + 6.5f);
		nvgLineTo(vg, r.pos.x + r.size.x - kPad, r.pos.y + r.size.y - kFoot + 6.5f);
		nvgStrokeColor(vg, t.lineSoft);
		nvgStroke(vg);
		// What the one under the mouse is
		const math::Vec foot(r.pos.x + kSide + kPad, r.pos.y + r.size.y - kFoot + 24.f);
		nvgSave(vg);
		nvgScissor(vg, foot.x, foot.y - 16.f, r.size.x - kSide - 2 * kPad, kFoot);
		if (const logic::Preset* const p = current()) {
			const std::string line = !p->text.empty() ? p->text : p->mine ? "Your preset." : p->author.empty() ? "" : "An example patch by " + p->author + ".";
			draw::text(vg, uiFont(), 12.5f, t.text, foot, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, line);
			draw::text(vg, uiFont(), 11.f, t.textDim, foot.plus(math::Vec(0, 20.f)), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, p->play);
		}
		else
			draw::text(vg, uiFont(), 11.f, t.textFaint, foot.plus(math::Vec(0, 10.f)), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE,
			           "Click opens   \xC2\xB7   right-click for more   \xC2\xB7   Esc closes");
		nvgRestore(vg);
		OpaqueWidget::draw(args);
	}

	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (!e.isConsumed() || !panel->box.contains(e.pos)) {
			if (e.action == GLFW_PRESS && !panel->box.contains(e.pos))
				hide();
			e.consume(this);
		}
	}

	void onHoverKey(const HoverKeyEvent& e) override {
		// Whatever has the keyboard, the rack behind gets no keys
		if (e.action == GLFW_PRESS && (e.key == GLFW_KEY_ESCAPE || e.key == GLFW_KEY_F5))
			hide();
		e.consume(this);
	}

	void onHoverScroll(const HoverScrollEvent& e) override {
		OpaqueWidget::onHoverScroll(e);
		e.consume(this);
	}
};


void SearchField::onSelectKey(const SelectKeyEvent& e) {
	if (e.action == GLFW_PRESS || e.action == GLFW_REPEAT) {
		int move = 0;
		switch (e.key) {
			case GLFW_KEY_ESCAPE:
			case GLFW_KEY_F5: browser->hide(); e.consume(this); return;
			case GLFW_KEY_ENTER:
			case GLFW_KEY_KP_ENTER: browser->open(browser->selected); e.consume(this); return;
			case GLFW_KEY_DOWN: move = kColumns; break;
			case GLFW_KEY_UP: move = -kColumns; break;
			case GLFW_KEY_RIGHT: move = text.empty() ? 1 : 0; break;
			case GLFW_KEY_LEFT: move = text.empty() ? -1 : 0; break;
		}
		if (move != 0) {
			browser->select(browser->selected < 0 ? 0 : browser->selected + move);
			e.consume(this);
			return;
		}
	}
	ui::TextField::onSelectKey(e);
}

void SearchField::onChange(const ChangeEvent& e) {
	browser->refresh();
}


constexpr float kRow = 27.f;

void CategoryList::draw(const DrawArgs& args) {
	const Theme& t = theme();
	for (int i = 0; i < (int) browser->categories.size(); ++i) {
		const std::string& c = browser->categories[i];
		const bool on = c == browser->category && browser->field->text.empty();
		const float y = i * kRow;
		if (on || i == hovered) {
			nvgBeginPath(args.vg);
			nvgRoundedRect(args.vg, 8.f, y, box.size.x - 12.f, kRow - 2.f, 4.f);
			nvgFillColor(args.vg, on ? color::alpha(t.accent, 0.22f) : t.chrome2);
			nvgFill(args.vg);
		}
		int count = 0;
		for (const logic::Preset& p : browser->presets)
			count += logic::inCategory(p, c);
		draw::text(args.vg, uiFont(), 12.5f, on ? t.text : t.textDim, math::Vec(kPad + 4.f, y + kRow / 2 - 1.f), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, c);
		draw::text(args.vg, uiFont(), 10.5f, t.textFaint, math::Vec(box.size.x - 12.f, y + kRow / 2 - 1.f), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, string::f("%d", count));
	}
}

void CategoryList::onButton(const ButtonEvent& e) {
	if (e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT)
		return;
	e.consume(this);
	const int i = (int) (e.pos.y / kRow);
	if (i >= (int) browser->categories.size())
		return;
	browser->category = browser->categories[i];
	browser->field->setText("");
	browser->refresh();
	browser->wantsKeyboard = true;
}

void CategoryList::onHover(const HoverEvent& e) {
	OpaqueWidget::onHover(e);
	hovered = (int) (e.pos.y / kRow);
}


int CardGrid::cardAt(math::Vec pos) const {
	for (int i = 0; i < (int) browser->shown.size(); ++i)
		if (card(i).contains(pos))
			return i;
	return -1;
}

void CardGrid::scrollTo(float y) {
	const int rows = ((int) browser->shown.size() + kColumns - 1) / kColumns;
	scroll = math::clamp(y, 0.f, std::max(0.f, rows * (cardH() + kGap) - kGap - box.size.y));
}

void CardGrid::draw(const DrawArgs& args) {
	const Theme& t = theme();
	NVGcontext* const vg = args.vg;
	nvgSave(vg);
	nvgScissor(vg, 0, 0, box.size.x, box.size.y);
	if (browser->shown.empty()) {
		const std::string why = !browser->field->text.empty() ? "Nothing found"
		                      : browser->category == logic::kFavourites ? "A star on a preset puts it here"
		                      : "\"Save this patch\" puts the rack as it is here";
		draw::text(vg, uiFont(), 13.f, t.textFaint, math::Vec(box.size.x / 2, 60.f), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, why);
	}
	for (int i = 0; i < (int) browser->shown.size(); ++i) {
		const math::Rect r = card(i);
		if (r.pos.y + r.size.y < 0.f || r.pos.y > box.size.y)
			continue;
		const logic::Preset& p = browser->presets[browser->shown[i]];
		const bool lit = i == browser->hovered || i == browser->selected;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, r.pos.x + 0.5f, r.pos.y + 0.5f, r.size.x - 1.f, r.size.y - 1.f, 5.f);
		nvgFillColor(vg, t.chrome2);
		nvgFill(vg);
		const math::Rect window(r.pos.x + 4.f, r.pos.y + 4.f, r.size.x - 8.f, r.size.y - kName - 4.f);
		nvgBeginPath(vg);
		nvgRect(vg, RECT_ARGS(window));
		nvgFillColor(vg, nvgRGB(0x0d, 0x0e, 0x10));
		nvgFill(vg);
		RackPicture* const pic = browser->picture(p);
		if (!pic->paste(args, window.shrink(math::Vec(3.f, 3.f))))
			draw::text(vg, uiFont(), 11.f, t.textFaint, window.getCenter(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE,
			           pic->state == RackPicture::FAILED ? "no picture" : "...");
		nvgBeginPath(vg);
		nvgRoundedRect(vg, r.pos.x + 0.5f, r.pos.y + 0.5f, r.size.x - 1.f, r.size.y - 1.f, 5.f);
		nvgStrokeWidth(vg, lit ? 1.5f : 1.f);
		nvgStrokeColor(vg, lit ? t.accent : t.line);
		nvgStroke(vg);
		nvgSave(vg);
		nvgIntersectScissor(vg, r.pos.x, r.pos.y, r.size.x - 30.f, r.size.y);
		draw::text(vg, uiFont(), 13.f, t.text, math::Vec(r.pos.x + 10.f, r.pos.y + r.size.y - 26.f), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, p.name);
		draw::text(vg, uiFont(), 10.5f, t.textFaint, math::Vec(r.pos.x + 10.f, r.pos.y + r.size.y - 11.f), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE,
		           p.category + (p.author.empty() || p.author == "JXMP" ? "" : " \xC2\xB7 " + p.author));
		nvgRestore(vg);
		if (p.favourite || lit)
			draw::text(vg, uiFont(), 16.f, p.favourite ? t.accent : t.textFaint, star(i).getCenter(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE,
			           p.favourite ? "\xE2\x98\x85" : "\xE2\x98\x86");
	}
	const int rows = ((int) browser->shown.size() + kColumns - 1) / kColumns;
	const float all = rows * (cardH() + kGap) - kGap;
	nvgResetScissor(vg);
	if (all > box.size.y) {
		nvgBeginPath(vg);
		nvgRoundedRect(vg, box.size.x + 4.f, box.size.y * scroll / all, 4.f, box.size.y * box.size.y / all, 2.f);
		nvgFillColor(vg, t.line);
		nvgFill(vg);
	}
	nvgRestore(vg);
}

void CardGrid::onButton(const ButtonEvent& e) {
	e.consume(this);
	if (e.action != GLFW_PRESS)
		return;
	const int i = cardAt(e.pos);
	if (i < 0)
		return;
	if (e.button == GLFW_MOUSE_BUTTON_RIGHT)
		browser->openMenu(i);
	else if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
		if (star(i).contains(e.pos))
			browser->toggleFavourite(i);
		else
			browser->open(i);
	}
}

void CardGrid::onHover(const HoverEvent& e) {
	OpaqueWidget::onHover(e);
	browser->hovered = cardAt(e.pos);
}

void CardGrid::onLeave(const LeaveEvent& e) {
	browser->hovered = -1;
}

void CardGrid::onHoverScroll(const HoverScrollEvent& e) {
	scrollTo(scroll - e.scrollDelta.y);
	browser->hovered = cardAt(e.pos);
	e.consume(this);
}


void SaveButton::draw(const DrawArgs& args) {
	const Theme& t = theme();
	draw::bevelBox(args.vg, box.zeroPos(), 4.f, hovered ? nvgRGB(0x4a, 0x4d, 0x55) : nvgRGB(0x3b, 0x3e, 0x45), nvgRGB(0x2f, 0x32, 0x38), nvgRGB(0, 0, 0));
	draw::text(args.vg, uiFont(), 12.f, t.text, box.size.div(2), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, "Save this patch");
}

void SaveButton::onButton(const ButtonEvent& e) {
	if (e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT)
		return;
	e.consume(this);
	browser->saveCurrent();
}


PresetBrowser* findBrowser() {
	for (widget::Widget* const w : APP->scene->children)
		if (PresetBrowser* const b = dynamic_cast<PresetBrowser*>(w))
			return b;
	return nullptr;
}

} // namespace


widget::Widget* createPresetBrowser() {
	PresetBrowser* const b = new PresetBrowser;
	b->hide();
	return b;
}

bool presetsShown() {
	const PresetBrowser* const b = findBrowser();
	return b != nullptr && b->visible;
}

void showPresets(const bool shown) {
	if (PresetBrowser* const b = findBrowser())
		if (b->visible != shown)
			b->setVisible(shown);
}


} // namespace patchcore
} // namespace rack
