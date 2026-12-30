/*
 * DISTRHO Cardinal Plugin
 * Copyright (C) 2021-2025 Filipe Coelho <falktx@falktx.com>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

/**
 * This file is an edited version of VCVRack's app/Scene.cpp
 * Copyright (C) 2016-2023 VCV.
 *
 * This program is free software: you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 3 of
 * the License, or (at your option) any later version.
 */

#include <app/Scene.hpp>
#include <app/Browser.hpp>
#include <app/TipWindow.hpp>
#include <app/MenuBar.hpp>
#include <context.hpp>
#include <engine/Engine.hpp>
#include <system.hpp>
#include <network.hpp>
#include <history.hpp>
#include <settings.hpp>
#include <patch.hpp>
#include <asset.hpp>

#ifdef NDEBUG
# undef DEBUG
#endif

#include "../CardinalCommon.hpp"
#include "../CardinalRemote.hpp"
#include "../WindowParameters.hpp"
#include "../patchcore/PatchCore.hpp"
#include "../patchcore/SpaceTaps.hpp"
#include <patchcore/Mixer.hpp>
#include <patchcore/Editor.hpp>

#include <algorithm>

namespace rack {
namespace app {


struct ResizeHandle : widget::OpaqueWidget {
	math::Vec size;

	void draw(const DrawArgs& args) override {
		nvgStrokeColor(args.vg, nvgRGBf(1, 1, 1));
		nvgStrokeWidth(args.vg, 1);

		nvgBeginPath(args.vg);
		nvgMoveTo(args.vg, box.size.x, 0);
		nvgLineTo(args.vg, 0, box.size.y);
		nvgStroke(args.vg);

		nvgBeginPath(args.vg);
		nvgMoveTo(args.vg, box.size.x + 5, 0);
		nvgLineTo(args.vg, 0, box.size.y + 5);
		nvgStroke(args.vg);

		nvgBeginPath(args.vg);
		nvgMoveTo(args.vg, box.size.x + 10, 0);
		nvgLineTo(args.vg, 0, box.size.y + 10);
		nvgStroke(args.vg);

		nvgStrokeColor(args.vg, nvgRGBf(0, 0, 0));

		nvgBeginPath(args.vg);
		nvgMoveTo(args.vg, box.size.x+1, 0);
		nvgLineTo(args.vg, 0, box.size.y+1);
		nvgStroke(args.vg);

		nvgBeginPath(args.vg);
		nvgMoveTo(args.vg, box.size.x + 6, 0);
		nvgLineTo(args.vg, 0, box.size.y + 6);
		nvgStroke(args.vg);

		nvgBeginPath(args.vg);
		nvgMoveTo(args.vg, box.size.x + 11, 0);
		nvgLineTo(args.vg, 0, box.size.y + 11);
		nvgStroke(args.vg);
	}

	void onHover(const HoverEvent& e) override {
		e.consume(this);
	}

	void onEnter(const EnterEvent& e) override {
		glfwSetCursor(APP->window->win, glfwCreateStandardCursor(GLFW_RESIZE_NWSE_CURSOR));
	}

	void onLeave(const LeaveEvent& e) override {
		glfwSetCursor(APP->window->win, nullptr);
	}

	void onDragStart(const DragStartEvent&) override {
		size = APP->window->getSize();
	}

	void onDragMove(const DragMoveEvent& e) override {
		size = size.plus(e.mouseDelta.mult(APP->window->pixelRatio));
		APP->window->setSize(size.round());
	}
};


struct Scene::Internal {
	ResizeHandle* resizeHandle = nullptr;

	// PatchCore workspace chrome, null on the Mini variant
	widget::Widget* quickSearch = nullptr;
	/** Cardinal's full-screen browser, used by the Classic look */
	widget::Widget* classicBrowser = nullptr;
	widget::Widget* navigator = nullptr;
	widget::Widget* transportBar = nullptr;
	widget::Widget* mixerView = nullptr;
	widget::Widget* editorView = nullptr;

	bool heldArrowKeys[4] = {};

	/** PatchCore: where a selection box drag on the rack started (a click is not a selection), and whether
	Ctrl was held then (only Ctrl+drag draws the selection box) */
	bool rackBoxStarted = false;
	bool rackBoxCtrl = false;
	math::Vec rackBoxStart;

	double lastSceneChangeTime = 0.0;
	int historyActionIndex = -1;
};


Scene::Scene() {
	internal = new Internal;

	rackScroll = new RackScrollWidget;
	addChild(rackScroll);

	rack = rackScroll->rackWidget;

	static bool patchcoreSettingsLoaded = false;
	if (!patchcoreSettingsLoaded) {
		patchcore::loadSettings();
		patchcoreSettingsLoaded = true;

	}
	patchcore::createRackFrame(rack);

	menuBar = createMenuBar();
	addChild(menuBar);

	if (!isMini()) {
		internal->navigator = patchcore::createNavigator();
		addChild(internal->navigator);
		internal->transportBar = patchcore::createTransportBar();
		addChild(internal->transportBar);
		internal->mixerView = patchcore::createMixerView();
		addChild(internal->mixerView);
		internal->editorView = patchcore::createEditorView();
		addChild(internal->editorView);
		// Audio start-up notices, under the top bar (empty in plugins)
		addChild(patchcore::createNoticeStrip());
		// Tutorials: step panel, highlight, first-start offer (above the rack, below the quick search)
		addChild(patchcore::createTutorialLayer());
	}

	browser = browserCreate();
	browser->hide();
	addChild(browser);
	internal->classicBrowser = browser;

	// PatchCore: right-click on the rack and Enter open the quick search instead of the full-screen browser
	if (!isMini()) {
		internal->quickSearch = patchcore::createQuickSearch();
		internal->quickSearch->hide();
		addChild(internal->quickSearch);
		addChild(patchcore::createPresetBrowser());
	}

	if (isStandalone() || isMini())
		return;

	internal->resizeHandle = new ResizeHandle;
	internal->resizeHandle->box.size = math::Vec(16, 16);
	addChild(internal->resizeHandle);
}


Scene::~Scene() {
	delete internal;
}


math::Vec Scene::getMousePos() {
	return mousePos;
}


void Scene::step() {
	if (APP->event->draggedWidget == nullptr)
		internal->rackBoxStarted = false;
	patchcore::devStep();

	if (APP->window->isFullScreen()) {
		// Expand RackScrollWidget to cover entire screen if fullscreen
		rackScroll->box.pos.y = 0;
	}
	else {
		// Always show MenuBar if not fullscreen
		menuBar->show();
		rackScroll->box.pos.y = menuBar->box.size.y;
	}

	if (internal->resizeHandle != nullptr)
		internal->resizeHandle->box.pos = box.size.minus(internal->resizeHandle->box.size);

	// Resize owned descendants
	menuBar->box.size.x = box.size.x;

	// PatchCore workspace: navigator on the right, transport at the bottom, rack in the remaining space
	patchcore::stepFlip();

	// PatchCore: knobs turn with the mouse wheel (View → PatchCore → "Mouse wheel turns knobs"). Cardinal restores
	// its settings from the window parameters before every event, so the value is stored there as well.
	static const float kWheelSensitivity[3] = {0.0002f, 0.0005f, 0.001f};  // fine, normal, coarse
	const float wheelSensitivity = kWheelSensitivity[math::clamp(patchcore::settings.wheelSensitivity, 0, 2)];
	if (patchcore::enabled() && (settings::knobScroll != patchcore::settings.wheelKnobs ||
	                             settings::knobScrollSensitivity != wheelSensitivity)) {
		settings::knobScroll = patchcore::settings.wheelKnobs;
		settings::knobScrollSensitivity = wheelSensitivity;
		if (APP->window != nullptr)
			WindowParametersSave(APP->window);
	}
	math::Rect rackRect(0, rackScroll->box.pos.y, box.size.x, box.size.y - rackScroll->box.pos.y);
	const bool patchcoreChrome = patchcore::enabled() && !APP->window->isFullScreen();

	if (internal->transportBar != nullptr) {
		const bool visible = patchcoreChrome && patchcore::settings.transportVisible;
		internal->transportBar->setVisible(visible);
		if (visible) {
			const float h = internal->transportBar->box.size.y;
			internal->transportBar->box.pos = math::Vec(0, box.size.y - h);
			internal->transportBar->box.size.x = box.size.x;
			rackRect.size.y -= h;
		}
	}

	if (internal->navigator != nullptr) {
		// Not with the Editor or the Mixer: it shows the rack, which they cover
		const bool visible = patchcoreChrome && patchcore::settings.navigatorVisible && !patchcore::editorShown() && !patchcore::mixerShown();
		internal->navigator->setVisible(visible);
		if (visible) {
			const float w = 132.f;
			internal->navigator->box = math::Rect(box.size.x - w, rackRect.pos.y, w, rackRect.size.y);
			rackRect.size.x -= w;
		}
	}

	// The rack asks the scene's browser to open: point it at the quick search in the PatchCore look
	if (internal->quickSearch != nullptr) {
		widget::Widget* const wanted = patchcore::enabled() ? internal->quickSearch : internal->classicBrowser;
		if (browser != wanted) {
			browser->hide();
			browser = wanted;
		}
	}

	rackScroll->box = rackRect;

	// Mixer view over the rack area (it hides itself when it closes)
	if (internal->mixerView != nullptr) {
		if (patchcore::mixerShown())
			internal->mixerView->show();
		internal->mixerView->box = rackRect;
	}
	if (internal->editorView != nullptr) {
		if (patchcore::editorShown())
			internal->editorView->show();
		internal->editorView->box = rackRect;
	}

	// Scroll RackScrollWidget with arrow keys (not while the Editor or the Mixer covers the rack: a key released
	// there never reaches the rack, so a held arrow would stay held)
	if (patchcore::editorShown() || patchcore::mixerShown())
		for (bool& held : internal->heldArrowKeys)
			held = false;
	math::Vec arrowDelta;
	if (internal->heldArrowKeys[0]) {
		arrowDelta.x -= 1;
	}
	if (internal->heldArrowKeys[1]) {
		arrowDelta.x += 1;
	}
	if (internal->heldArrowKeys[2]) {
		arrowDelta.y -= 1;
	}
	if (internal->heldArrowKeys[3]) {
		arrowDelta.y += 1;
	}

	if (!arrowDelta.isZero()) {
		int mods = APP->window->getMods();
		float arrowSpeed = 32.f;
		if ((mods & RACK_MOD_MASK) == RACK_MOD_CTRL)
			arrowSpeed /= 4.f;
		if ((mods & RACK_MOD_MASK) == GLFW_MOD_SHIFT)
			arrowSpeed *= 4.f;
		if ((mods & RACK_MOD_MASK) == (RACK_MOD_CTRL | GLFW_MOD_SHIFT))
			arrowSpeed /= 16.f;

		rackScroll->offset += arrowDelta * arrowSpeed;
	}

	if (remoteUtils::RemoteDetails* const remoteDetails = remoteUtils::getRemote()) {
		idleRemote(remoteDetails);

		if (remoteDetails->autoDeploy && remoteDetails->connected) {
			const int actionIndex = APP->history->actionIndex;
			const double time = system::getTime();

			if (internal->historyActionIndex == -1) {
				internal->historyActionIndex = actionIndex;
				internal->lastSceneChangeTime = time;
			} else if (remoteDetails->first ||
				(internal->historyActionIndex != actionIndex
				&& actionIndex > 0
				&& time - internal->lastSceneChangeTime >= 1.0)) {
				if (remoteDetails->first) {
					remoteDetails->first = false;
					remoteUtils::sendFullPatchToRemote(remoteDetails);
				} else {
					const std::string& name(APP->history->actions[actionIndex - 1]->name);
					static const std::vector<std::string> ignoredNames = {
						"move knob",
						"move modules",
						"move switch",
					};
					if (std::find(ignoredNames.cbegin(), ignoredNames.cend(), name) == ignoredNames.cend()) {
						d_debug("action '%s'\n", APP->history->actions[actionIndex - 1]->name.c_str());
						remoteUtils::sendFullPatchToRemote(remoteDetails);

						if (remoteDetails->screenshot) {
							window::generateScreenshot();
						}
					}
				}
				internal->historyActionIndex = actionIndex;
				internal->lastSceneChangeTime = time;
			}
		}
	}

	Widget::step();
}


void Scene::draw(const DrawArgs& args) {
	const float flipScale = patchcore::flipScaleX();
	if (flipScale >= 1.f) {
		Widget::draw(args);
		return;
	}

	// PatchCore flip animation: squash the rack view horizontally around its center
	for (widget::Widget* const child : children) {
		if (!child->isVisible())
			continue;
		if (child != rackScroll) {
			drawChild(child, args);
			continue;
		}
		nvgBeginPath(args.vg);
		nvgRect(args.vg, RECT_ARGS(rackScroll->box));
		nvgFillColor(args.vg, patchcore::theme().chrome0);
		nvgFill(args.vg);

		const math::Vec center = rackScroll->box.getCenter();
		nvgSave(args.vg);
		nvgTranslate(args.vg, center.x, 0);
		nvgScale(args.vg, flipScale, 1.f);
		nvgTranslate(args.vg, -center.x, 0);
		drawChild(child, args);
		nvgRestore(args.vg);
	}
}


void Scene::onHover(const HoverEvent& e) {
	mousePos = e.pos;
	if (mousePos.y < menuBar->box.size.y) {
		menuBar->show();
	}
	OpaqueWidget::onHover(e);
}


void Scene::onDragHover(const DragHoverEvent& e) {
	mousePos = e.pos;

	// PatchCore: the rack's selection box only with Ctrl+drag (Shift+click adds a single module). A plain
	// drag on the rack or on a module panel draws and selects nothing; the rack is not told about the movement,
	// so its box stays empty. With Ctrl the box selects only after a real drag (6 px), not on a click.
	const bool rackBox = patchcore::enabled() && e.origin == rack && e.button == GLFW_MOUSE_BUTTON_LEFT;
	if (rackBox && !internal->rackBoxStarted) {
		internal->rackBoxStarted = true;
		internal->rackBoxCtrl = (APP->window->getMods() & RACK_MOD_MASK) == RACK_MOD_CTRL;
		internal->rackBoxStart = e.pos;
	}
	if (rackBox && !internal->rackBoxCtrl)
		return;

	OpaqueWidget::onDragHover(e);

	if (rackBox && e.pos.minus(internal->rackBoxStart).norm() < 6.f)
		rack->deselectAll();
}


void Scene::onHoverKey(const HoverKeyEvent& e) {
	// PatchCore: the open Editor gets the keys first (its Ctrl+Z / C / V / A, Delete and the arrows are for the notes,
	// not for the hidden rack); what it leaves goes on as usual, except the arrows (they would scroll the rack)
	const bool editor = patchcore::editorShown();
	if (editor) {
		OpaqueWidget::onHoverKey(e);
		if (e.isConsumed())
			return;
		if (e.key == GLFW_KEY_LEFT || e.key == GLFW_KEY_RIGHT || e.key == GLFW_KEY_UP || e.key == GLFW_KEY_DOWN) {
			e.consume(this);
			return;
		}
	}

	// PatchCore: while the Mixer or the Editor covers the rack, the rack's own keys would act on modules nobody sees
	// (delete, bypass, select, paste, zoom, scroll, Enter's module browser; in the Editor also the rack's undo).
	// File keys, Space and the F keys stay.
	if (editor || patchcore::mixerShown()) {
		if (e.key == GLFW_KEY_LEFT || e.key == GLFW_KEY_RIGHT || e.key == GLFW_KEY_UP || e.key == GLFW_KEY_DOWN) {
			e.consume(this);
			return;
		}
		const int mods = e.mods & RACK_MOD_MASK;
		const std::string& k = e.keyName;
		const bool ctrl = mods == RACK_MOD_CTRL, ctrlShift = mods == (RACK_MOD_CTRL | GLFW_MOD_SHIFT);
		const bool rackOnly =
			(ctrl && (k == "a" || k == "c" || k == "v" || k == "i" || k == "r" || k == "u" || k == "e" || k == "d" ||
			          k == "-" || k == "=" || k == "+" || k == "0" || k == "1" || k == "2")) ||
			(ctrlShift && (k == "a" || k == "d")) ||
			(editor && (ctrl || ctrlShift) && k == "z") ||
			(mods == 0 && (e.key == GLFW_KEY_DELETE || e.key == GLFW_KEY_BACKSPACE || e.key == GLFW_KEY_ENTER ||
			               e.key == GLFW_KEY_KP_ENTER));
		if (rackOnly) {
			// The Mixer's own children (its strips) still get them first
			if (!editor)
				OpaqueWidget::onHoverKey(e);
			e.consume(this);
			return;
		}
	}

	// Key commands that override children
	if (e.action == GLFW_PRESS || e.action == GLFW_REPEAT) {
		// DEBUG("key '%d '%c' scancode %d '%c' keyName '%s'", e.key, e.key, e.scancode, e.scancode, e.keyName.c_str());
		if (e.keyName == "n" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			patchUtils::loadTemplateDialog(false);
			e.consume(this);
		}
		if (e.keyName == "q" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			patchUtils::quitDialog();
			e.consume(this);
		}
		if (e.keyName == "o" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			patchUtils::loadDialog();
			e.consume(this);
		}
		if (e.keyName == "o" && (e.mods & RACK_MOD_MASK) == (RACK_MOD_CTRL | GLFW_MOD_SHIFT)) {
			patchUtils::revertDialog();
			e.consume(this);
		}
		if (e.keyName == "s" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			// NOTE: for plugin versions it will do nothing if path is empty, intentionally
			if (APP->patch->path.empty()) {
				if (isStandalone())
					patchUtils::saveAsDialog();
			} else {
				patchUtils::saveDialog(APP->patch->path);
			}
			e.consume(this);
		}
		if (e.keyName == "s" && (e.mods & RACK_MOD_MASK) == (RACK_MOD_CTRL | GLFW_MOD_SHIFT)) {
			patchUtils::saveAsDialog();
			e.consume(this);
		}
		if (e.keyName == "z" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			APP->history->undo();
			e.consume(this);
		}
		if (e.keyName == "z" && (e.mods & RACK_MOD_MASK) == (RACK_MOD_CTRL | GLFW_MOD_SHIFT)) {
			APP->history->redo();
			e.consume(this);
		}
		if (e.keyName == "-" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			float zoom = std::log2(APP->scene->rackScroll->getZoom());
			zoom *= 2;
			zoom = std::ceil(zoom - 0.01f) - 1;
			zoom /= 2;
			APP->scene->rackScroll->setZoom(std::pow(2.f, zoom));
			e.consume(this);
		}
		// Numpad has a "+" key, but the main keyboard section hides it under "="
		if ((e.keyName == "=" || e.keyName == "+") && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			float zoom = std::log2(APP->scene->rackScroll->getZoom());
			zoom *= 2;
			zoom = std::floor(zoom + 0.01f) + 1;
			zoom /= 2;
			APP->scene->rackScroll->setZoom(std::pow(2.f, zoom));
			e.consume(this);
		}
		if ((e.keyName == "0" || e.keyName == "1") && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			APP->scene->rackScroll->setZoom(1.f);
			e.consume(this);
		}
		if (e.keyName == "2" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			APP->scene->rackScroll->setZoom(2.f);
			e.consume(this);
		}
		// PatchCore: F1 and F3 have their own meaning (below)
		if (e.key == GLFW_KEY_F1 && (e.mods & RACK_MOD_MASK) == 0 && !patchcore::enabled()) {
			patchUtils::openBrowser("https://vcvrack.com/manual/");
			e.consume(this);
		}
		if (e.key == GLFW_KEY_F3 && (e.mods & RACK_MOD_MASK) == 0 && !patchcore::enabled()) {
			settings::cpuMeter ^= true;
			e.consume(this);
		}
		if (e.key == GLFW_KEY_F7 && (e.mods & RACK_MOD_MASK) == 0) {
			if (remoteUtils::RemoteDetails* const remoteDetails = remoteUtils::getRemote())
			{
				if (remoteDetails->connected) {
					remoteUtils::sendFullPatchToRemote(remoteDetails);

					if (remoteDetails->screenshot) {
						window::generateScreenshot();
					}
				}
			}
			e.consume(this);
		}
		if (e.key == GLFW_KEY_F9 && (e.mods & RACK_MOD_MASK) == 0) {
			window::generateScreenshot();
			e.consume(this);
		}
#ifdef DISTRHO_OS_WASM
		if (e.key == GLFW_KEY_F11 && (e.mods & RACK_MOD_MASK) == 0) {
			APP->window->setFullScreen(!APP->window->isFullScreen());
			// The MenuBar will be hidden when the mouse moves over the RackScrollWidget.
			// menuBar->hide();
			e.consume(this);
		}
#endif

		// Module selections
		if (e.keyName == "a" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			rack->selectAll();
			e.consume(this);
		}
		if (e.keyName == "a" && (e.mods & RACK_MOD_MASK) == (RACK_MOD_CTRL | GLFW_MOD_SHIFT)) {
			rack->deselectAll();
			e.consume(this);
		}
		if (e.keyName == "c" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			if (rack->hasSelection()) {
				rack->copyClipboardSelection();
				e.consume(this);
			}
		}
		if (e.keyName == "i" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			if (rack->hasSelection()) {
				rack->resetSelectionAction();
				e.consume(this);
			}
		}
		if (e.keyName == "r" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			if (rack->hasSelection()) {
				rack->randomizeSelectionAction();
				e.consume(this);
			}
		}
		if (e.keyName == "u" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			if (rack->hasSelection()) {
				rack->disconnectSelectionAction();
				e.consume(this);
			}
		}
		if (e.keyName == "e" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			if (rack->hasSelection()) {
				rack->bypassSelectionAction(!rack->isSelectionBypassed());
				e.consume(this);
			}
		}
		if (e.keyName == "d" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			if (rack->hasSelection()) {
				rack->cloneSelectionAction(false);
				e.consume(this);
			}
		}
		if (e.keyName == "d" && (e.mods & RACK_MOD_MASK) == (RACK_MOD_CTRL | GLFW_MOD_SHIFT)) {
			if (rack->hasSelection()) {
				rack->cloneSelectionAction(true);
				e.consume(this);
			}
		}
		if ((e.key == GLFW_KEY_DELETE || e.key == GLFW_KEY_BACKSPACE) && (e.mods & RACK_MOD_MASK) == 0) {
			if (rack->hasSelection()) {
				rack->deleteSelectionAction();
				e.consume(this);
			}
		}
	}

	// Scroll RackScrollWidget with arrow keys
	if (e.action == GLFW_PRESS || e.action == GLFW_RELEASE) {
		if (e.key == GLFW_KEY_LEFT) {
			internal->heldArrowKeys[0] = (e.action == GLFW_PRESS);
			e.consume(this);
		}
		if (e.key == GLFW_KEY_RIGHT) {
			internal->heldArrowKeys[1] = (e.action == GLFW_PRESS);
			e.consume(this);
		}
		if (e.key == GLFW_KEY_UP) {
			internal->heldArrowKeys[2] = (e.action == GLFW_PRESS);
			e.consume(this);
		}
		if (e.key == GLFW_KEY_DOWN) {
			internal->heldArrowKeys[3] = (e.action == GLFW_PRESS);
			e.consume(this);
		}
	}

	if (e.isConsumed())
		return;
	if (!editor)  // the Editor had them already
		OpaqueWidget::onHoverKey(e);
	if (e.isConsumed())
		return;

	// Key commands that can be overridden by children
	if (e.action == GLFW_PRESS || e.action == GLFW_REPEAT) {
		if (e.keyName == "v" && (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
			rack->pasteClipboardAction();
			e.consume(this);
		}
		if ((e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER) && (e.mods & RACK_MOD_MASK) == 0) {
			browser->show();
			e.consume(this);
		}

		// PatchCore shortcuts
		if (patchcore::enabled() && (e.mods & RACK_MOD_MASK) == 0) {
			// Tab, F1, F3 and F4 toggle or open something: only a fresh press counts, a held key's repeat does not
			const bool fresh = e.action == GLFW_PRESS;
			if (!fresh && (e.key == GLFW_KEY_TAB || e.key == GLFW_KEY_F1 || e.key == GLFW_KEY_F3 || e.key == GLFW_KEY_F4 || e.key == GLFW_KEY_F5)) {
				e.consume(this);
				return;
			}
			if (e.key == GLFW_KEY_TAB && (patchcore::mixerShown() || patchcore::editorShown())) {
				patchcore::showMixer(false);
				patchcore::showEditor(false);
				e.consume(this);
			}
			else if (e.key == GLFW_KEY_TAB) {
				patchcore::setViewSide(patchcore::targetViewSide() == patchcore::VIEW_FRONT ? patchcore::VIEW_BACK
				                                                                           : patchcore::VIEW_FRONT);
				e.consume(this);
			}
			// Esc leaves the Mixer / Editor wherever the mouse is (over the transport bar, the menu bar or a lesson
			// panel too, not only over the view); in the rack it keeps its usual meaning
			if (e.key == GLFW_KEY_ESCAPE && fresh && (patchcore::mixerShown() || patchcore::editorShown())) {
				patchcore::showMixer(false);
				patchcore::showEditor(false);
				e.consume(this);
			}
			// One Space plays / pauses, a double Space stops and goes back to the start. Only fresh presses count:
			// a held Space would keep toggling with the key repeat.
			if (e.key == GLFW_KEY_SPACE) {
				static ::patchcore::SpaceTaps taps;
				if (e.action == GLFW_PRESS) {
					if (taps.press(system::getTime()) == ::patchcore::SpaceTaps::STOP)
						patchcore::transportStop();
					else
						patchcore::transportTogglePlay();
				}
				e.consume(this);
			}
			// F1 Rack, F2 Back, F3 Mixer, F4 Editor, F5 Presets. A module's manual is in its right-click menu (Info > User manual).
			if (e.key == GLFW_KEY_F1) {
				patchcore::showMixer(false);
				patchcore::showEditor(false);
				patchcore::setViewSide(patchcore::VIEW_FRONT);
				e.consume(this);
			}
			if (e.key == GLFW_KEY_F2) {
				patchcore::showMixer(false);
				patchcore::showEditor(false);
				patchcore::setViewSide(patchcore::VIEW_BACK);
				e.consume(this);
			}
			if (e.key == GLFW_KEY_F3) {
				if (patchcore::mixerAvailable())
					patchcore::showMixer(!patchcore::mixerShown());
				e.consume(this);
			}
			if (e.key == GLFW_KEY_F4) {
				if (patchcore::editorAvailable())
					patchcore::showEditor(!patchcore::editorShown());
				e.consume(this);
			}
			if (e.key == GLFW_KEY_F5) {
				patchcore::showPresets(true);
				e.consume(this);
			}
		}
	}
}


void Scene::onPathDrop(const PathDropEvent& e) {
	if (e.paths.size() >= 1) {
		const std::string& path = e.paths[0];
		std::string extension = system::getExtension(path);

		if (extension == ".vcv") {
			patchUtils::loadPathDialog(path);
			e.consume(this);
			return;
		}
		if (extension == ".vcvs") {
			APP->scene->rack->loadSelection(path);
			e.consume(this);
			return;
		}
	}

	OpaqueWidget::onPathDrop(e);
}


} // namespace app
} // namespace rack
