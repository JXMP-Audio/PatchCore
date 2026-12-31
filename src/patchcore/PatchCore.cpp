/*
 * PatchCore frontend for DISTRHO Cardinal
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "PatchCore.hpp"

#include <asset.hpp>
#include <color.hpp>
#include <context.hpp>
#include <history.hpp>
#include <logger.hpp>
#include <system.hpp>
#include <app/CableWidget.hpp>
#include <app/ModuleWidget.hpp>
#include <app/PortWidget.hpp>
#include <app/RackScrollWidget.hpp>
#include <app/RackWidget.hpp>
#include <app/Scene.hpp>
#include <patch.hpp>
#include <patchcore/Mixer.hpp>
#include <patchcore/Editor.hpp>
#include <widget/FramebufferWidget.hpp>

#include <cstdlib>

#include <jansson.h>

#ifdef NDEBUG
# undef DEBUG
#endif

#include "../CardinalCommon.hpp"

namespace rack {
namespace patchcore {


Settings settings;
ViewSide viewSide = VIEW_FRONT;


static Theme makeDarkTheme() {
	Theme t;
	t.chrome0 = color::fromHexString("#111214");
	t.chrome1 = color::fromHexString("#18191c");
	t.chrome2 = color::fromHexString("#202226");
	t.chrome3 = color::fromHexString("#2a2c31");
	t.chrome4 = color::fromHexString("#34373d");
	t.line = color::fromHexString("#3a3d44");
	t.lineSoft = color::fromHexString("#2b2d32");
	t.text = color::fromHexString("#d7d9dd");
	t.textDim = color::fromHexString("#8c919a");
	t.textFaint = color::fromHexString("#5e636b");
	t.accent = color::fromHexString("#f29b38");
	t.select = color::fromHexString("#5aaeff");
	t.rec = color::fromHexString("#e5413a");
	t.play = color::fromHexString("#4fd17a");
	t.lcdBg = color::fromHexString("#0a130d");
	t.lcdFg = color::fromHexString("#86f5a8");
	t.lcdDim = color::fromHexString("#2c5a3a");
	t.wall = color::fromHexString("#141518");
	return t;
}


const Theme& theme() {
	static const Theme dark = makeDarkTheme();
	return dark;
}


std::string envEncode(const std::string& value) {
	static const char digits[] = "0123456789abcdef";
	std::string out = "hex:";
	for (const unsigned char c : value) {
		out += digits[c >> 4];
		out += digits[c & 15];
	}
	return out;
}

std::string envDecode(const char* value) {
	if (value == nullptr)
		return std::string();
	const std::string v = value;
	if (v.compare(0, 4, "hex:") != 0)
		return v;
	auto nibble = [](char c) { return c >= 'a' ? c - 'a' + 10 : c >= 'A' ? c - 'A' + 10 : c - '0'; };
	std::string out;
	for (size_t k = 4; k + 1 < v.size(); k += 2)
		out += (char) (nibble(v[k]) << 4 | nibble(v[k + 1]));
	return out;
}

void leaveHovered() {
	if (APP != nullptr && APP->event != nullptr)
		APP->event->setHoveredWidget(nullptr);
}

void forgetTouchedParam(widget::Widget* tree) {
	if (tree == nullptr || APP == nullptr || APP->scene == nullptr || APP->scene->rack == nullptr)
		return;
	for (widget::Widget* w = APP->scene->rack->getTouchedParam(); w != nullptr; w = w->parent)
		if (w == tree) {
			APP->scene->rack->setTouchedParam(nullptr);
			return;
		}
}

bool enabled() {
	return !isMini();
}


static int frontScopes = 0;

FrontScope::FrontScope() { ++frontScopes; }
FrontScope::~FrontScope() { --frontScopes; }

bool isBackView() {
	return frontScopes == 0 && enabled() && viewSide == VIEW_BACK;
}


PortSide portSide(app::PortWidget* const port) {
	app::ModuleWidget* const mw = port->getAncestorOfType<app::ModuleWidget>();
	if (const SidedModuleWidget* const sided = dynamic_cast<const SidedModuleWidget*>(mw))
		return sided->portSide(port->type, port->portId);
	return SIDE_FRONT;
}


bool hasBackPorts(app::ModuleWidget* const mw) {
	if (dynamic_cast<SidedModuleWidget*>(mw) == nullptr)
		return false;
	for (app::PortWidget* const port : mw->getPorts()) {
		if (portSide(port) == SIDE_BACK)
			return true;
	}
	return false;
}


PortSide cableSide(app::CableWidget* const cw) {
	if (cw->outputPort != nullptr && cw->inputPort != nullptr)
		return portSide(cw->outputPort) == portSide(cw->inputPort) ? portSide(cw->outputPort) : SIDE_FRONT;
	if (cw->outputPort != nullptr)
		return portSide(cw->outputPort);
	if (cw->inputPort != nullptr)
		return portSide(cw->inputPort);
	return SIDE_FRONT;
}


static std::string settingsPath() {
	return asset::config("PatchCore.json");
}


void loadSettings() {
	const std::string path = settingsPath();
	if (!system::isFile(path))
		return;

	json_error_t error;
	json_t* const rootJ = json_load_file(path.c_str(), 0, &error);
	if (!rootJ) {
		WARN("PatchCore: could not parse %s: %s", path.c_str(), error.text);
		return;
	}

	// "theme" is no longer read: the Classic (plain Cardinal) look was removed, PatchCore always uses its own UI
	if (json_t* const j = json_object_get(rootJ, "mountScrews"))
		settings.mountScrews = json_boolean_value(j);
	if (json_t* const j = json_object_get(rootJ, "navigatorVisible"))
		settings.navigatorVisible = json_boolean_value(j);
	if (json_t* const j = json_object_get(rootJ, "transportVisible"))
		settings.transportVisible = json_boolean_value(j);
	if (json_t* const j = json_object_get(rootJ, "wheelKnobs"))
		settings.wheelKnobs = json_boolean_value(j);
	if (json_t* const j = json_object_get(rootJ, "lockCursor"))
		settings.lockCursor = json_boolean_value(j);
	if (json_t* const j = json_object_get(rootJ, "wheelSensitivity"))
		settings.wheelSensitivity = math::clamp((int) json_integer_value(j), 0, 2);

	if (json_t* const j = json_object_get(rootJ, "tutorialsDone")) {
		settings.tutorialsDone.clear();
		for (size_t i = 0; i < json_array_size(j); ++i)
			if (json_is_string(json_array_get(j, i)))
				settings.tutorialsDone.push_back(json_string_value(json_array_get(j, i)));
	}
	if (json_t* const j = json_object_get(rootJ, "favouritePresets")) {
		settings.favouritePresets.clear();
		for (size_t i = 0; i < json_array_size(j); ++i)
			if (json_is_string(json_array_get(j, i)))
				settings.favouritePresets.push_back(json_string_value(json_array_get(j, i)));
	}
	if (json_t* const j = json_object_get(rootJ, "tutorialOffered"))
		settings.tutorialOffered = json_boolean_value(j);
	if (json_t* const j = json_object_get(rootJ, "language"))
		if (json_is_string(j))
			settings.language = json_string_value(j);

	json_decref(rootJ);
}


bool lockCursor() {
	return settings.lockCursor;
}


void saveSettings() {
	json_t* const rootJ = json_object();
	json_object_set_new(rootJ, "mountScrews", json_boolean(settings.mountScrews));
	json_object_set_new(rootJ, "navigatorVisible", json_boolean(settings.navigatorVisible));
	json_object_set_new(rootJ, "transportVisible", json_boolean(settings.transportVisible));
	json_object_set_new(rootJ, "wheelKnobs", json_boolean(settings.wheelKnobs));
	json_object_set_new(rootJ, "wheelSensitivity", json_integer(settings.wheelSensitivity));
	json_object_set_new(rootJ, "lockCursor", json_boolean(settings.lockCursor));

	json_t* const doneJ = json_array();
	for (const std::string& id : settings.tutorialsDone)
		json_array_append_new(doneJ, json_string(id.c_str()));
	json_object_set_new(rootJ, "tutorialsDone", doneJ);
	json_t* const favouritesJ = json_array();
	for (const std::string& key : settings.favouritePresets)
		json_array_append_new(favouritesJ, json_string(key.c_str()));
	json_object_set_new(rootJ, "favouritePresets", favouritesJ);
	json_object_set_new(rootJ, "tutorialOffered", json_boolean(settings.tutorialOffered));
	json_object_set_new(rootJ, "language", json_string(settings.language.c_str()));

	const std::string path = settingsPath();
	if (json_dump_file(rootJ, path.c_str(), JSON_INDENT(2)) != 0)
		WARN("PatchCore: could not save %s", path.c_str());

	json_decref(rootJ);
}


std::shared_ptr<window::Font> uiFont() {
	return APP->window->loadFont(asset::system("res/fonts/DejaVuSans.ttf"));
}


std::shared_ptr<window::Font> labelFont() {
	return APP->window->loadFont(asset::system("res/fonts/Nunito-Bold.ttf"));
}


std::shared_ptr<window::Font> monoFont() {
	return APP->window->loadFont(asset::system("res/fonts/ShareTechMono-Regular.ttf"));
}


void setAllFramebuffersDirty(widget::Widget* const w) {
	if (widget::FramebufferWidget* const fbw = dynamic_cast<widget::FramebufferWidget*>(w))
		fbw->setDirty();
	for (widget::Widget* const child : w->children)
		setAllFramebuffersDirty(child);
}


// Flip animation: the rack squashes horizontally, swaps sides at the midpoint, then expands again
static constexpr const double kFlipHalfDuration = 0.09;
static double flipTime = -INFINITY;
static ViewSide flipTarget = VIEW_FRONT;


void setViewSide(ViewSide side) {
	// A cable being dragged must stay on its side: a flip now would let it end on the other side
	if (APP->scene->rack->getIncompleteCable() != nullptr)
		return;
	if (side == viewSide && side == flipTarget)
		return;
	flipTarget = side;
	flipTime = system::getTime();
}


void stepFlip() {
	if (flipTarget != viewSide && timeSinceFlip() >= kFlipHalfDuration)
		viewSide = flipTarget;
}


float flipScaleX() {
	const double t = timeSinceFlip();
	if (t >= kFlipHalfDuration * 2)
		return 1.f;
	return std::max(0.02f, (float) std::fabs(std::cos(M_PI * 0.5 * t / kFlipHalfDuration)));
}


ViewSide targetViewSide() {
	return flipTarget;
}




double timeSinceFlip() {
	return system::getTime() - flipTime;
}


// Empty defaults when the local DevBridge.cpp is not built in (src/Makefile defines PATCHCORE_DEV_BRIDGE then)
#ifndef PATCHCORE_DEV_BRIDGE
void devBridgeStep() {}
void devBridgeDraw(NVGcontext*) {}
void devBridgeFrameDone(int, int) {}
bool devBridgeHoldsMouse() {
	return false;
}
#endif


void devStep() {
	static int frame = 0;
	++frame;
	devBridgeStep();

	if (frame == 1) {
		bool loaded = false;
		if (const char* const pathEnv = std::getenv("PATCHCORE_DEV_PATCH")) {
			const std::string path = envDecode(pathEnv);
			try {
				APP->patch->load(path);
				APP->patch->path = path;
				loaded = true;
			}
			catch (Exception& e) {
				WARN("PatchCore: could not load %s: %s", path.c_str(), e.what());
				if (std::getenv("PATCHCORE_RESTORE_PATH") != nullptr)
					showNotice(std::string("The patch could not be reopened after the restart; it is kept in ") + path);
			}
		}
		else {
			const std::string path = startPatch();
			if (!path.empty()) {
				try {
					APP->patch->load(path);
					APP->patch->path = path;
					APP->history->setSaved();
					APP->patch->pushRecentPath(path);
				}
				catch (Exception& e) {
					WARN("PatchCore: could not load %s: %s", path.c_str(), e.what());
					APP->patch->loadTemplate();
					APP->scene->rackScroll->reset();
					showNotice("Could not open " + system::getFilename(path) + ": " + e.what());
				}
			}
		}
		// After restartApp(): the patch came from a temporary file; give it back its own path and unsaved state.
		// Only when it loaded: otherwise the temporary file is the user's work and stays where it is.
		const char* const original = std::getenv("PATCHCORE_RESTORE_PATH");
		if (original != nullptr && loaded) {
			if (const char* const tmp = std::getenv("PATCHCORE_DEV_PATCH"))
				system::remove(envDecode(tmp));
			// "path:" prefix, so an untitled patch (empty path) survives Windows' environment
			const std::string restored = envDecode(original);
			APP->patch->path = restored.compare(0, 5, "path:") == 0 ? restored.substr(5) : restored;
			const char* const modified = std::getenv("PATCHCORE_RESTORE_MODIFIED");
			if (modified != nullptr && std::string(modified) == "1")
				APP->history->savedIndex = -1;
			else
				APP->history->setSaved();
#ifdef ARCH_WIN
			_putenv_s("PATCHCORE_RESTORE_PATH", "");
			_putenv_s("PATCHCORE_RESTORE_MODIFIED", "");
			_putenv_s("PATCHCORE_DEV_PATCH", "");
#else
			unsetenv("PATCHCORE_RESTORE_PATH");
			unsetenv("PATCHCORE_RESTORE_MODIFIED");
			unsetenv("PATCHCORE_DEV_PATCH");
#endif
		}
		if (const char* const view = std::getenv("PATCHCORE_DEV_VIEW"))
			viewSide = flipTarget = std::string(view) == "back" ? VIEW_BACK : VIEW_FRONT;
	}

	// Applied a few frames later, after the patch has set its own zoom and offset
	if (frame == 3) {
		if (const char* const zoom = std::getenv("PATCHCORE_DEV_ZOOM"))
			APP->scene->rackScroll->setZoom(std::atof(zoom));
		if (const char* const offset = std::getenv("PATCHCORE_DEV_OFFSET")) {
			float x = 0.f, y = 0.f;
			if (std::sscanf(offset, "%f,%f", &x, &y) == 2)
				APP->scene->rackScroll->setGridOffset(math::Vec(x, y));
		}
		if (std::getenv("PATCHCORE_DEV_CHECK") != nullptr)
			devCheck();  // closes the app
		if (std::getenv("PATCHCORE_DEV_MIXER") != nullptr)
			showMixer(true);
		// "start,end" in beats: the loop on (a test of the Editor's loop without the mouse)
		if (const char* const loop = std::getenv("PATCHCORE_DEV_LOOP")) {
			double a = 0.0, b = 0.0;
			if (std::sscanf(loop, "%lf,%lf", &a, &b) == 2)
				transportSetLoop(a, b, true);
		}
		// A lesson by id (a test of the tutorial panel)
		if (const char* const lesson = std::getenv("PATCHCORE_DEV_TUTORIAL"))
			openTutorial(lesson);
		// After the lesson: its start patch may bring the editor module
		if (std::getenv("PATCHCORE_DEV_EDITOR") != nullptr)
			showEditor(true);
		if (std::getenv("PATCHCORE_DEV_CLICK") != nullptr)
			transportSetMetronome(true);
		if (std::getenv("PATCHCORE_DEV_AUDIO_DIALOG") != nullptr)
			showAudioSettings();
		if (const char* const select = std::getenv("PATCHCORE_DEV_SELECT")) {
			const std::vector<app::ModuleWidget*> modules = APP->scene->rack->getModules();
			const size_t index = std::atoi(select);
			if (index < modules.size())
				APP->scene->rack->select(modules[index]);
		}
	}
}


namespace draw {


void bevelBox(NVGcontext* vg, math::Rect r, float radius, NVGcolor top, NVGcolor bottom, NVGcolor border) {
	nvgBeginPath(vg);
	nvgRoundedRect(vg, RECT_ARGS(r), radius);
	nvgFillPaint(vg, nvgLinearGradient(vg, r.pos.x, r.pos.y, r.pos.x, r.pos.y + r.size.y, top, bottom));
	nvgFill(vg);
	nvgStrokeWidth(vg, 1.f);
	nvgStrokeColor(vg, border);
	nvgStroke(vg);

	// light top edge
	nvgBeginPath(vg);
	nvgMoveTo(vg, r.pos.x + radius, r.pos.y + 1.f);
	nvgLineTo(vg, r.pos.x + r.size.x - radius, r.pos.y + 1.f);
	nvgStrokeColor(vg, nvgRGBAf(1, 1, 1, 0.12f));
	nvgStroke(vg);
}


void insetBox(NVGcontext* vg, math::Rect r, float radius, NVGcolor bg) {
	nvgBeginPath(vg);
	nvgRoundedRect(vg, RECT_ARGS(r), radius);
	nvgFillColor(vg, bg);
	nvgFill(vg);

	// inner shadow from the top
	nvgBeginPath(vg);
	nvgRoundedRect(vg, RECT_ARGS(r), radius);
	nvgFillPaint(vg, nvgBoxGradient(vg, r.pos.x, r.pos.y + 2.f, r.size.x, r.size.y, radius, 5.f,
	                                nvgRGBAf(0, 0, 0, 0), nvgRGBAf(0, 0, 0, 0.6f)));
	nvgFill(vg);

	// lit bottom lip
	nvgBeginPath(vg);
	nvgMoveTo(vg, r.pos.x + radius, r.pos.y + r.size.y + 0.5f);
	nvgLineTo(vg, r.pos.x + r.size.x - radius, r.pos.y + r.size.y + 0.5f);
	nvgStrokeWidth(vg, 1.f);
	nvgStrokeColor(vg, color::fromHexString("#3a3d44"));
	nvgStroke(vg);
}


void screw(NVGcontext* vg, math::Vec c, float radius, float angle) {
	// head
	nvgBeginPath(vg);
	nvgCircle(vg, c.x, c.y, radius);
	nvgFillPaint(vg, nvgRadialGradient(vg, c.x - radius * 0.35f, c.y - radius * 0.35f, radius * 0.1f, radius * 1.2f,
	                                   nvgRGB(0xe6, 0xe8, 0xeb), nvgRGB(0x6c, 0x70, 0x77)));
	nvgFill(vg);
	nvgStrokeWidth(vg, 0.8f);
	nvgStrokeColor(vg, nvgRGBA(0, 0, 0, 0x90));
	nvgStroke(vg);

	// cross slot
	nvgSave(vg);
	nvgTranslate(vg, c.x, c.y);
	nvgRotate(vg, angle);
	const float s = radius * 0.62f;
	nvgBeginPath(vg);
	nvgMoveTo(vg, -s, 0);
	nvgLineTo(vg, s, 0);
	nvgMoveTo(vg, 0, -s);
	nvgLineTo(vg, 0, s);
	nvgStrokeWidth(vg, radius * 0.32f);
	nvgLineCap(vg, NVG_ROUND);
	nvgStrokeColor(vg, nvgRGBA(0x2a, 0x2c, 0x30, 0xe0));
	nvgStroke(vg);
	nvgRestore(vg);
}


void hole(NVGcontext* vg, math::Vec c, float radius) {
	nvgBeginPath(vg);
	nvgCircle(vg, c.x, c.y + 0.6f, radius);
	nvgFillColor(vg, nvgRGBAf(1, 1, 1, 0.18f));
	nvgFill(vg);
	nvgBeginPath(vg);
	nvgCircle(vg, c.x, c.y, radius);
	nvgFillColor(vg, nvgRGB(0x0b, 0x0c, 0x0e));
	nvgFill(vg);
}


void text(NVGcontext* vg, std::shared_ptr<window::Font> font, float size, NVGcolor color, math::Vec pos, int align,
          const std::string& s, float letterSpacing) {
	if (!font || font->handle < 0)
		return;
	nvgFontFaceId(vg, font->handle);
	nvgFontSize(vg, size);
	nvgTextLetterSpacing(vg, letterSpacing);
	nvgTextAlign(vg, align);
	nvgFillColor(vg, color);
	nvgText(vg, pos.x, pos.y, s.c_str(), nullptr);
}


void lcdText(NVGcontext* vg, float size, math::Vec pos, int align, const std::string& s, NVGcolor color) {
	std::shared_ptr<window::Font> font = monoFont();
	if (!font || font->handle < 0)
		return;
	nvgFontFaceId(vg, font->handle);
	nvgFontSize(vg, size);
	nvgTextLetterSpacing(vg, 0.f);
	nvgTextAlign(vg, align);
	// glow
	nvgFontBlur(vg, 4.f);
	nvgFillColor(vg, color::alpha(color, 0.45f));
	nvgText(vg, pos.x, pos.y, s.c_str(), nullptr);
	nvgFontBlur(vg, 0.f);
	nvgFillColor(vg, color);
	nvgText(vg, pos.x, pos.y, s.c_str(), nullptr);
}


} // namespace draw
} // namespace patchcore
} // namespace rack
