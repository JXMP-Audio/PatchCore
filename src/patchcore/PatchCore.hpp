/*
 * PatchCore frontend for DISTRHO Cardinal
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <math.hpp>
#include <nanovg.h>
#include <widget/Widget.hpp>
#include <window/Window.hpp>
#include <patchcore/SidedModuleWidget.hpp>

namespace rack {

namespace app {
struct CableWidget;
struct ModuleWidget;
struct PortWidget;
struct RackWidget;
}

namespace plugin {
struct Model;
}

namespace ui {
struct Menu;
}

namespace patchcore {

enum ViewSide {
	VIEW_FRONT = 0,
	VIEW_BACK,
};

/** Color tokens of the PatchCore look */
struct Theme {
	NVGcolor chrome0, chrome1, chrome2, chrome3, chrome4;
	NVGcolor line, lineSoft;
	NVGcolor text, textDim, textFaint;
	NVGcolor accent, select, rec, play;
	NVGcolor lcdBg, lcdFg, lcdDim;
	NVGcolor wall;
};

/** Persistent PatchCore options, stored in the `PatchCore.json` sidecar next to Cardinal's own settings. */
struct Settings {
	/** Draw mount screws on JXMP panels that have no screw widgets */
	bool mountScrews = true;
	bool navigatorVisible = true;
	bool transportVisible = true;
	/** Mouse wheel turns knobs (drives Rack's "scroll wheel knob control" in the PatchCore look) */
	bool wheelKnobs = true;
	/** Wheel sensitivity on knobs: 0 fine (one notch ≈ 1 %), 1 normal, 2 coarse (Rack's default) */
	int wheelSensitivity = 0;
	/** Dragging a knob hides the pointer and holds it in place, so the edge of the screen is no limit */
	bool lockCursor = true;
	/** Ids of finished tutorial lessons */
	std::vector<std::string> tutorialsDone;
	/** Presets with a star (file names, "mine/" before the user's own) */
	std::vector<std::string> favouritePresets;
	/** The "New to modular?" offer was shown once */
	bool tutorialOffered = false;
	/** Language of the PatchCore UI: "en" or the code of a file in the JXMP plugin's res/lang */
	std::string language = "en";
};

extern Settings settings;

/** Current rack side. Runtime only, always starts at the front. */
extern ViewSide viewSide;

void loadSettings();
/** settings.lockCursor, for Window.cpp */
bool lockCursor();
void saveSettings();

/** Before a window opens over the rack from the keyboard: the mouse did not move, so what is under it would keep its
 * tooltip on top of the window. */
void leaveHovered();
/** True when the PatchCore look is active (always, except in the Mini variant). */
bool enabled();
/** Before a widget tree outside the rack is deleted (the Mixer or Editor view): the rack's last touched knob must not
 * point into it (Rack clears it only when a module is removed; a dangling one crashed the next clear, e.g. on exit). */
/** A path handed to the restarted process through the environment, as "hex:" + hex digits: pure ASCII, so
Windows' ANSI environment functions keep a UTF-8 path intact. envDecode() also takes a plain value. */
std::string envEncode(const std::string& value);
std::string envDecode(const char* value);
void forgetTouchedParam(widget::Widget* tree);

/** True when the rack shows its back: PatchCore enabled and flipped. */
bool isBackView();
/** While it lives, modules are the front side whichever way the rack is turned (pictures of modules) */
struct FrontScope {
	FrontScope();
	~FrontScope();
};

/** Side of a socket: what its module widget says, SIDE_FRONT for basic modules. */
PortSide portSide(app::PortWidget* port);

/** True when the module widget is a SidedModuleWidget with at least one back port. */
bool hasBackPorts(app::ModuleWidget* mw);

/** Side a cable is drawn on: the side of its ports. A cable whose ends disagree (hand-edited patch) is on the front. */
PortSide cableSide(app::CableWidget* cw);

const Theme& theme();

/** Fonts that ship with Rack in res/fonts, available in every plugin format. */
std::shared_ptr<window::Font> uiFont();
std::shared_ptr<window::Font> labelFont();
std::shared_ptr<window::Font> monoFont();

/** Mark every FramebufferWidget below `w` dirty, used after theme switches. */
void setAllFramebuffersDirty(widget::Widget* w);


namespace draw {

/** Vertical gradient box with a 1px light top edge and a dark border, like the mockup's buttons and bars. */
void bevelBox(NVGcontext* vg, math::Rect r, float radius, NVGcolor top, NVGcolor bottom, NVGcolor border);

/** Recessed box with an inner shadow, used for LCDs and inputs. */
void insetBox(NVGcontext* vg, math::Rect r, float radius, NVGcolor bg);

/** Phillips screw head. */
void screw(NVGcontext* vg, math::Vec center, float radius, float angle);

/** Round rack hole (dark with a lit lower lip). */
void hole(NVGcontext* vg, math::Vec center, float radius);

/** Single line of text. `align` uses NVG_ALIGN_* flags. Letter spacing in px. */
void text(NVGcontext* vg, std::shared_ptr<window::Font> font, float size, NVGcolor color, math::Vec pos, int align,
          const std::string& s, float letterSpacing = 0.f);

/** Text with a soft glow, for LCD readouts. */
void lcdText(NVGcontext* vg, float size, math::Vec pos, int align, const std::string& s, NVGcolor color);

} // namespace draw


/** Switch the rack between front and back, starting the flip animation. */
void setViewSide(ViewSide side);

/** Side the rack is flipping to (equals viewSide when no flip is running). */
ViewSide targetViewSide();

/** Seconds since the last flip started. */
double timeSinceFlip();

/** Advances the flip animation; swaps viewSide at its midpoint. Called from Scene::step(). */
void stepFlip();

/** Horizontal scale of the rack view during the flip animation, 1 when idle. */
float flipScaleX();


// Chrome helpers (TopBar.cpp)

float textWidth(std::shared_ptr<window::Font> font, float size, const std::string& s, float letterSpacing);
/** Gradient bar background used by the top bar and the transport bar. */
void drawBarBackground(NVGcontext* vg, math::Vec size, bool topEdgeIsBorder);
/** PatchCore look for the File/Edit/View/Engine/Help buttons. */
void drawMenuButton(NVGcontext* vg, math::Vec size, const std::string& text, bool hovered);
float menuButtonWidth(const std::string& text);

widget::Widget* createTopBarLogo();
/** View segment (Rack/Back/Browser/Mixer) and the patch name LCD. */
widget::Widget* createTopBarCenter();
/** The least width the center needs: the view switch without its key hints (they are in the Shortcuts menu) */
float topBarCenterMinWidth(widget::Widget* center);
/** Sheen slider and selection status. */
widget::Widget* createTopBarRight();

/** Right-edge minimap of the rack with a draggable viewport (Navigator.cpp). */
widget::Widget* createNavigator();
/** Background color of a module panel, read from its SVG. */
NVGcolor panelColor(app::ModuleWidget* mw);


// Back panel (BackPanel.cpp)

/** Draws the generated back plate of a module: plate, stencilled name, sticker, power header and jack labels. */
void drawBackPanel(app::ModuleWidget* mw, NVGcontext* vg);
/** Draws the whole back of a module (plate and sockets) in module coordinates. */
void drawModuleBack(app::ModuleWidget* mw, const widget::Widget::DrawArgs& args);
/** Color of the topmost solid panel SVG shape under `point` (module coordinates) with an area of at least `minArea`. */
bool panelColorAt(app::ModuleWidget* mw, math::Vec point, float minArea, NVGcolor* color);


// Quick search (QuickSearch.cpp, with module creation helpers in custom/Browser.cpp)

/** Mixer view over the rack area (MixerView.cpp); visible while patchcore::mixerShown(). */
widget::Widget* createMixerView();
/** Editor view over the rack area (EditorView.cpp); visible while patchcore::editorShown(). */
widget::Widget* createEditorView();

/** Preset browser over everything (Presets.cpp), hidden until showPresets(true) */
widget::Widget* createPresetBrowser();
bool presetsShown();
void showPresets(bool shown);

/** Compact module finder opened at the mouse (QuickSearch.cpp). */
widget::Widget* createQuickSearch();
/** Fuzzy search over brand, plugin, name, description and tags; best matches first. */
std::vector<plugin::Model*> searchModels(const std::string& search);
/** Adds a module at the mouse position, like clicking it in the modal browser. */
app::ModuleWidget* addModelAtMouse(plugin::Model* model);
/** Adds a module at the nearest free rack slot to `pos` (rack coordinates). */
app::ModuleWidget* addModelAt(plugin::Model* model, math::Vec pos);


// Transport (PatchCoreUI.cpp, built per plugin variant)

widget::Widget* createTransportBar();

// Audio settings (AudioSettings.cpp, built per plugin variant; standalone only)

/** Opens the Audio Settings dialog (does nothing in plugins). */
void showAudioSettings();
/** A message for the strip under the top bar (replaces the current one until dismissed). */
void showNotice(const std::string& text);
/** The text of the notice strip: a message from showNotice() or the audio start-up notice, "" if none. */
std::string audioNotice();
/** Standalone: the patch the app was started with (a double-clicked .vcv file), "" if none. */
std::string startPatch();
/** Restarts the standalone with the current patch (its path and unsaved state are kept). */
void restartApp();
/** The amber notice strip under the top bar. */
widget::Widget* createNoticeStrip();
/** Interactive tutorials (Tutorial.cpp) */
struct TutorialInfo {
	std::string id, title, description;
	/** lesson.json parses */
	bool available;
	bool done;
	/** Needs the standalone app (Editor, transport buttons); unavailable in a plugin */
	bool standaloneOnly = false;
};
std::vector<TutorialInfo> tutorialList();
/** Asks to save unsaved work, opens the lesson's start patch untitled and starts the lesson */
void openTutorial(const std::string& id);
/** "en" plus every language in res/lang: (code, name in that language) */
std::vector<std::pair<std::string, std::string>> languages();
/** Loads settings.language if it changed */
void applyLanguage();
/** Full-scene layer: step panel, highlight, first-start offer */
widget::Widget* createTutorialLayer();
/** PATCHCORE_DEV_CHECK: checks every JXMP module panel and logs the problems, then closes the app (DevCheck.cpp) */
void devCheck();
/** The lesson list (title, check mark when done, description) as menu items: Help → Tutorials and the Learn button */
void appendTutorialItems(ui::Menu* menu);
/** A lesson is running in the current scene */
bool tutorialRunning();
/** True when the internal transport drives the engine (standalone without a timebase master). */
bool transportIsInternal();
void transportTogglePlay();
/** Standalone transport: stop and go back to 1.1.1 (the stop button, a double Space) */
void transportStop();
/** Standalone transport: play from 1.1.1 (an opened patch plays at once) */
void transportPlayFromStart();
/** Standalone transport: the loop between `start` and `end` (beats from the song start) on or off */
void transportSetLoop(double start, double end, bool on);
void transportSetMetronome(bool on);


/** Development aid, called from Scene::step(). Reads PATCHCORE_DEV_* environment variables once:
PATCHCORE_DEV_PATCH (patch to load), PATCHCORE_DEV_ZOOM, PATCHCORE_DEV_OFFSET ("x,y" grid offset),
PATCHCORE_DEV_VIEW ("back"), PATCHCORE_DEV_SELECT (index of a module to select), PATCHCORE_DEV_MIXER (open the
Mixer view), PATCHCORE_DEV_AUDIO_DIALOG (open Audio Settings). After restartApp(): PATCHCORE_RESTORE_PATH and
PATCHCORE_RESTORE_MODIFIED bring back the patch's own path and unsaved state. */
void devStep();

/** MCP bridge for development (DevBridge.cpp: local, not in git; built in only when the file exists, active only
with PATCHCORE_MCP=1). Without the file these are empty defaults in PatchCore.cpp. */
/** Each frame, first thing in devStep(): runs queued commands on the UI thread */
void devBridgeStep();
/** After the scene is drawn (scene units, pixel ratio applied): the Claude cursor above everything */
void devBridgeDraw(NVGcontext* vg);
/** After the frame (framebuffer size in pixels): screenshots */
void devBridgeFrameDone(int fbWidth, int fbHeight);
/** True while Claude holds a mouse button down: the real mouse is then ignored (it would add to Claude's drag) */
bool devBridgeHoldsMouse();

/** Draws the 19" rack frame (ears, rails, recesses) around the occupied rack rows.
Inserted into RackWidget below the module container. Hides the stock RailWidget while PatchCore is enabled. */
widget::Widget* createRackFrame(app::RackWidget* rack);

} // namespace patchcore

namespace app {
/** Applies the PatchCore view (front without sockets, or back) to a module's children. Defined in override/ModuleWidget.cpp. */
void ModuleWidget_syncPatchCoreView(ModuleWidget* mw);
}

} // namespace rack

// Tutorial internals for the development MCP bridge (Tutorial.cpp). TutorialLogic.hpp defines the types.
namespace patchcore_tutorial {
struct RackState;
}
namespace rack {
namespace patchcore {
/** The rack as the lessons see it (modules, ports, params, cables, view, transport, song) */
patchcore_tutorial::RackState tutorialSnapshot();
} // namespace patchcore
} // namespace rack
