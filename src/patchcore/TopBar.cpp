/*
 * PatchCore frontend for DISTRHO Cardinal
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "PatchCore.hpp"
#include <patchcore/Mixer.hpp>
#include <patchcore/Editor.hpp>

#include <app/RackWidget.hpp>
#include <app/Scene.hpp>
#include <context.hpp>
#include <helpers.hpp>
#include <history.hpp>
#include <patch.hpp>
#include <settings.hpp>
#include <string.hpp>
#include <system.hpp>
#include <ui/Menu.hpp>
#include <widget/OpaqueWidget.hpp>

namespace rack {
namespace patchcore {


float textWidth(std::shared_ptr<window::Font> font, float size, const std::string& s, float letterSpacing) {
	if (!font || font->handle < 0)
		return 0.f;
	NVGcontext* const vg = APP->window->vg;
	nvgSave(vg);
	nvgFontFaceId(vg, font->handle);
	nvgFontSize(vg, size);
	nvgTextLetterSpacing(vg, letterSpacing);
	const float w = nvgTextBounds(vg, 0, 0, s.c_str(), nullptr, nullptr);
	nvgRestore(vg);
	return w;
}


void drawBarBackground(NVGcontext* const vg, math::Vec size, bool topEdgeIsBorder) {
	nvgBeginPath(vg);
	nvgRect(vg, 0, 0, size.x, size.y);
	nvgFillPaint(vg, nvgLinearGradient(vg, 0, 0, 0, size.y, nvgRGB(0x26, 0x28, 0x2c), nvgRGB(0x1c, 0x1d, 0x21)));
	nvgFill(vg);

	nvgStrokeWidth(vg, 1.f);
	// inner highlight
	nvgBeginPath(vg);
	nvgMoveTo(vg, 0, topEdgeIsBorder ? 1.5f : 0.5f);
	nvgLineTo(vg, size.x, topEdgeIsBorder ? 1.5f : 0.5f);
	nvgStrokeColor(vg, nvgRGB(0x34, 0x37, 0x3d));
	nvgStroke(vg);
	// black border
	nvgBeginPath(vg);
	if (topEdgeIsBorder) {
		nvgMoveTo(vg, 0, 0.5f);
		nvgLineTo(vg, size.x, 0.5f);
	}
	else {
		nvgMoveTo(vg, 0, size.y - 0.5f);
		nvgLineTo(vg, size.x, size.y - 0.5f);
	}
	nvgStrokeColor(vg, nvgRGB(0, 0, 0));
	nvgStroke(vg);
}


void drawMenuButton(NVGcontext* const vg, math::Vec size, const std::string& text, bool hovered) {
	const Theme& t = theme();
	if (hovered) {
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, size.x, size.y, 4.f);
		nvgFillColor(vg, t.chrome3);
		nvgFill(vg);
	}
	draw::text(vg, uiFont(), 13.f, hovered ? t.text : t.textDim, math::Vec(size.x * 0.5f, size.y * 0.5f),
	           NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, text);
}


float menuButtonWidth(const std::string& text) {
	return textWidth(uiFont(), 13.f, text, 0.f) + 16.f;
}


/** App logo: a patch-cable glyph and the product name */
struct Logo : widget::Widget {
	void draw(const DrawArgs& args) override {
		NVGcontext* const vg = args.vg;
		const Theme& t = theme();
		const float cy = box.size.y * 0.5f;

		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, cy - 11.f, 22.f, 22.f, 5.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, 0, cy - 11.f, 0, cy + 11.f, nvgRGB(0x3a, 0x3d, 0x44), nvgRGB(0x1c, 0x1d, 0x21)));
		nvgFill(vg);
		nvgStrokeWidth(vg, 1.f);
		nvgStrokeColor(vg, nvgRGB(0, 0, 0));
		nvgStroke(vg);

		// cable between two jacks
		nvgBeginPath(vg);
		nvgMoveTo(vg, 6.f, cy + 4.f);
		nvgBezierTo(vg, 6.f, cy + 10.f, 16.f, cy - 10.f, 16.f, cy - 4.f);
		nvgStrokeWidth(vg, 2.6f);
		nvgLineCap(vg, NVG_ROUND);
		nvgStrokeColor(vg, t.accent);
		nvgStroke(vg);
		for (const math::Vec p : {math::Vec(6.f, cy + 4.f), math::Vec(16.f, cy - 4.f)}) {
			nvgBeginPath(vg);
			nvgCircle(vg, p.x, p.y, 2.6f);
			nvgFillColor(vg, t.text);
			nvgFill(vg);
		}

		draw::text(vg, labelFont(), 15.f, t.text, math::Vec(30.f, cy), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, "PATCHCORE", 2.2f);
	}
};


/** Segmented view switch: Rack | Back | Search | Mixer | Editor, the presets and Learn (the tutorial list) */
struct ViewSegment : widget::OpaqueWidget {
	struct Item {
		std::string label;
		std::string key;
		// set by step()
		float x;
		float w;
	};
	std::vector<Item> items = {
		{"Rack", "F1", 0.f, 0.f},
		{"Back", "F2", 0.f, 0.f},
		{"Search", "Enter", 0.f, 0.f},
		{"Mixer", "F3", 0.f, 0.f},
		{"Editor", "F4", 0.f, 0.f},
		{"Presets", "F5", 0.f, 0.f},
		{"Learn", "", 0.f, 0.f},
	};

	bool isOn(size_t i) const {
		switch (i) {
			case 0: return !mixerShown() && !editorShown() && targetViewSide() == VIEW_FRONT;
			case 1: return !mixerShown() && !editorShown() && targetViewSide() == VIEW_BACK;
			case 2: return APP->scene->browser->isVisible();
			case 3: return mixerShown();
			case 4: return editorShown();
			case 5: return presetsShown();
			default: return tutorialRunning();
		}
	}

	bool isDisabled(size_t i) const {
		// The Mixer view needs a console (JX-CONSOLE) in the rack
		// ... and the Editor view an editor module (JX-EDIT)
		return (i == 3 && !mixerAvailable()) || (i == 4 && !editorAvailable());
	}

	/** The width it may take (set by the top bar); in less than its full width the key hints go */
	float maxWidth = INFINITY;
	bool compact = false;
	float compactWidth = 0.f;

	float layout(bool keys) {
		float x = 2.f;
		for (Item& item : items) {
			item.x = x;
			item.w = textWidth(uiFont(), 13.f, item.label, 0.f) + (keys ? 22.f : 18.f);
			if (keys && !item.key.empty())
				item.w += textWidth(monoFont(), 10.f, item.key, 0.f) + 6.f;
			x += item.w;
		}
		return x + 2.f;
	}

	void step() override {
		compactWidth = layout(false);
		compact = layout(true) > maxWidth;
		box.size.x = layout(!compact);
		OpaqueWidget::step();
	}

	int itemAt(math::Vec pos) const {
		for (size_t i = 0; i < items.size(); ++i) {
			if (pos.x >= items[i].x && pos.x < items[i].x + items[i].w)
				return i;
		}
		return -1;
	}

	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		const int i = itemAt(e.pos);
		if (i < 0 || isDisabled(i))
			return;
		switch (i) {
			case 0: showMixer(false); showEditor(false); setViewSide(VIEW_FRONT); break;
			case 1: showMixer(false); showEditor(false); setViewSide(VIEW_BACK); break;
			case 2: APP->scene->browser->show(); break;
			case 3: showMixer(!mixerShown()); break;
			case 4: showEditor(!editorShown()); break;
			case 5: showPresets(true); break;
			case 6: {
				// The lesson list, under the button
				ui::Menu* const menu = createMenu();
				menu->box.pos = getAbsoluteOffset(math::Vec(items[6].x, box.size.y));
				menu->addChild(createMenuLabel("Tutorials"));
				appendTutorialItems(menu);
				break;
			}
		}
		e.consume(this);
	}

	void draw(const DrawArgs& args) override {
		NVGcontext* const vg = args.vg;
		const Theme& t = theme();

		draw::insetBox(vg, box.zeroPos(), 6.f, nvgRGB(0x0d, 0x0e, 0x10));

		for (size_t i = 0; i < items.size(); ++i) {
			const Item& item = items[i];
			const math::Rect r(item.x, 2.f, item.w, box.size.y - 4.f);
			if (isOn(i))
				draw::bevelBox(vg, r, 4.f, nvgRGB(0x41, 0x44, 0x4b), nvgRGB(0x33, 0x36, 0x3c), nvgRGB(0, 0, 0));

			NVGcolor color = isOn(i) ? color::WHITE : t.textDim;
			if (isDisabled(i))
				color = color::alpha(t.textDim, 0.35f);

			float x = r.pos.x + (compact ? 9.f : 11.f);
			draw::text(vg, uiFont(), 13.f, color, math::Vec(x, r.pos.y + r.size.y * 0.5f), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, item.label);
			if (!compact && !item.key.empty()) {
				x += textWidth(uiFont(), 13.f, item.label, 0.f) + 6.f;
				draw::text(vg, monoFont(), 10.f, t.textFaint, math::Vec(x, r.pos.y + r.size.y * 0.5f + 1.f),
				           NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, item.key);
			}
		}
	}
};


/** LCD capsule with the patch file name and an "edited" flag */
struct PatchNameLcd : widget::Widget {
	void draw(const DrawArgs& args) override {
		NVGcontext* const vg = args.vg;
		const Theme& t = theme();
		draw::insetBox(vg, box.zeroPos(), 4.f, t.lcdBg);

		std::string name = APP->patch->path.empty() ? "Untitled patch" : system::getFilename(APP->patch->path);
		const bool edited = !APP->history->isSaved();

		nvgSave(vg);
		nvgIntersectScissor(vg, 0, 0, box.size.x, box.size.y);
		const float cy = box.size.y * 0.5f + 1.f;
		draw::lcdText(vg, 13.f, math::Vec(12.f, cy), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, name, t.lcdFg);
		if (edited) {
			const float x = 12.f + textWidth(monoFont(), 13.f, name, 0.f) + 10.f;
			draw::lcdText(vg, 11.f, math::Vec(x, cy), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, "* edited", t.lcdDim);
		}
		nvgRestore(vg);
	}
};


/** Selection summary, plus frame rate when the performance meters are on */
struct StatusText : widget::Widget {
	int frameCount = 0;
	double frameTotal = 0.0;
	double fps = 0.0;

	void step() override {
		const double frameDuration = APP->window->getLastFrameDuration();
		if (std::isfinite(frameDuration)) {
			frameTotal += frameDuration;
			++frameCount;
		}
		if (frameTotal >= 1.0) {
			fps = frameCount / frameTotal;
			frameTotal = 0.0;
			frameCount = 0;
		}
		Widget::step();
	}

	void draw(const DrawArgs& args) override {
		const Theme& t = theme();
		const size_t count = APP->scene->rack->getSelected().size();
		std::string text;
		if (count == 0)
			text = "No selection";
		else if (count == 1)
			text = "1 module selected";
		else
			text = string::f("%d modules selected", (int) count);
		if (rack::settings::cpuMeter)
			text = string::f("%.0f fps  ·  ", fps) + text;
		draw::text(args.vg, uiFont(), 12.f, t.textDim, math::Vec(box.size.x, box.size.y * 0.5f),
		           NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, text);
	}
};


struct TopBarCenter : widget::Widget {
	ViewSegment* segment;
	PatchNameLcd* lcd;

	TopBarCenter() {
		segment = new ViewSegment;
		addChild(segment);
		lcd = new PatchNameLcd;
		addChild(lcd);
	}

	void step() override {
		Widget::step();
		segment->maxWidth = box.size.x;
		segment->box.pos = math::Vec(0, (box.size.y - 30.f) * 0.5f);
		segment->box.size.y = 30.f;
		// The LCD takes what is left of the width given by the menu bar
		lcd->box.pos = math::Vec(segment->box.size.x + 14.f, (box.size.y - 28.f) * 0.5f);
		lcd->box.size = math::Vec(std::min(300.f, box.size.x - lcd->box.pos.x), 28.f);
		lcd->setVisible(lcd->box.size.x >= 120.f);
	}
};


struct TopBarRight : widget::Widget {
	StatusText* status;

	TopBarRight() {
		status = new StatusText;
		addChild(status);
		box.size.x = 360.f;
	}

	void step() override {
		status->box = math::Rect(0, 0, box.size.x, box.size.y);
		status->setVisible(status->box.size.x >= 100.f);
		Widget::step();
	}
};


widget::Widget* createTopBarLogo() {
	Logo* const logo = new Logo;
	logo->box.size.x = 150.f;
	return logo;
}


widget::Widget* createTopBarCenter() {
	return new TopBarCenter;
}


float topBarCenterMinWidth(widget::Widget* const center) {
	TopBarCenter* const c = dynamic_cast<TopBarCenter*>(center);
	return c ? c->segment->compactWidth : 0.f;
}


widget::Widget* createTopBarRight() {
	return new TopBarRight;
}


} // namespace patchcore
} // namespace rack
