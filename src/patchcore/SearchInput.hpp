/*
 * PatchCore frontend for DISTRHO Cardinal
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * The search field of the preset browser and the module finder: a text field in the colours of the theme, with its text
 * in the middle of its height.
 */

#pragma once

#include "PatchCore.hpp"

#include <blendish.h>
#include <context.hpp>
#include <ui/TextField.hpp>
#include <widget/event.hpp>

namespace rack {
namespace patchcore {

struct SearchInput : ui::TextField {
	/** Where the text of a standard (21 px high) field starts in this one */
	math::Vec inset() const { return math::Vec(6.f, std::round((box.size.y - BND_WIDGET_HEIGHT) / 2.f)); }

	void draw(const DrawArgs& args) override {
		const Theme& t = theme();
		const bool active = APP->event->getSelectedWidget() == this;
		const math::Vec at = inset();
		nvgSave(args.vg);
		draw::insetBox(args.vg, box.zeroPos(), 4.f, t.chrome0);
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0.5f, 0.5f, box.size.x - 1.f, box.size.y - 1.f, 4.f);
		nvgStrokeWidth(args.vg, 1.f);
		nvgStrokeColor(args.vg, active ? t.accent : t.line);
		nvgStroke(args.vg);
		nvgIntersectScissor(args.vg, 2.f, 0.f, box.size.x - 4.f, box.size.y);
		nvgTextLetterSpacing(args.vg, 0.f);  // a heading drawn before may have left its own
		if (text.empty())
			bndIconLabelCaret(args.vg, at.x, at.y, box.size.x - 2 * at.x, BND_WIDGET_HEIGHT, -1, t.textFaint, 13, placeholder.c_str(), t.textFaint, 0, -1);
		bndIconLabelCaret(args.vg, at.x, at.y, box.size.x - 2 * at.x, BND_WIDGET_HEIGHT, -1, t.text, 13, text.c_str(),
		                  color::alpha(t.accent, 0.4f), std::min(cursor, selection), active ? std::max(cursor, selection) : -1);
		nvgRestore(args.vg);
	}

	int getTextPosition(math::Vec mousePos) override { return ui::TextField::getTextPosition(mousePos.minus(inset())); }
};

} // namespace patchcore
} // namespace rack
