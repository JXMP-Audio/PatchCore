/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * A 14 HP panel with a window and nine places for knobs: three rows of three. Used by JX-VOX, JX-TAPE, JX-WAVE, JX-BELL,
 * JX-GLITCH and JX-PHASE.
 */

#pragma once

#include "JXMPWidget.hpp"

struct JXMPGridWidget : JXMPModuleWidget {
	typedef std::vector<jxmp::style::Mark> Marks;

	static Marks percent() { return {{0.f, "0"}, {0.25f, ""}, {0.5f, ""}, {0.75f, ""}, {1.f, "100"}}; }
	static Marks ends(const char* low, const char* high, float from = 0.f, float to = 1.f) {
		return {{from, low}, {from + (to - from) * 0.25f, ""}, {from + (to - from) * 0.5f, ""}, {from + (to - from) * 0.75f, ""}, {to, high}};
	}

	void grid(engine::Module* module, const char* title, NVGcolor color, const char* first, const char* second, const char* third) {
		setup(module, title, color, 14);
		styled();
		section(4.f, 20.5f, 63.12f, 50.f, first);
		section(4.f, 73.5f, 63.12f, 21.f, second);
		section(4.f, 98.f, 63.12f, 19.5f, third);
	}
	static math::Vec place(int row, int column) {
		static const float x[3] = {15.f, 35.56f, 56.1f}, y[3] = {60.f, 87.f, 109.5f};
		return math::Vec(x[column], y[row]);
	}
	void name(int row, int column, const char* text) {
		static const float y[3] = {49.f, 78.f, 102.f};
		label(math::Vec(place(row, column).x, y[row]), text, 7.5f);
	}
	/** The first knob is the large one in the colour of the module */
	void cell(int row, int column, const char* text, int param, float low, float high, const Marks& marks, jxmp::style::Cap cap = jxmp::style::CAP_WHITE) {
		const bool main = row == 0 && column == 0;
		name(row, column, text);
		knob(place(row, column), param, main ? 12.f : row == 2 ? 7.f : 9.f, main ? jxmp::style::CAP_MAIN : cap, low, high, marks);
	}
	template <class TWindow, class TModule>
	void window(TModule* module) {
		TWindow* const w = new TWindow;
		w->module = module;
		w->box = math::Rect(mm2px(math::Vec(5.5f, 24.f)), mm2px(math::Vec(60.1f, 20.f)));
		addChild(w);
	}
	/** Sockets on the back: inputs in two columns, outputs in the third */
	void sockets(engine::Module* module, const std::vector<int>& left, const std::vector<int>& middle, const std::vector<int>& outs) {
		for (size_t i = 0; i < left.size(); ++i)
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(14.f, 38.f + i * 20.f)), module, left[i]));
		for (size_t i = 0; i < middle.size(); ++i)
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(35.f, 38.f + i * 20.f)), module, middle[i]));
		for (size_t i = 0; i < outs.size(); ++i)
			addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(57.f, 38.f + i * 20.f)), module, outs[i]));
	}
};

/** A lit window in the colour of the module: draws the glass and calls lit() on the light layer */
struct JXMPWindow : widget::TransparentWidget {
	NVGcolor color = jxmp::style::vfdLit();
	virtual void lit(NVGcontext* vg) = 0;
	void draw(const DrawArgs& args) override { jxmp::style::vfdWindow(args.vg, box.size, color); }
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1) {
			const float pad = jxmp::style::vfdBezel(box.size);
			nvgSave(args.vg);
			nvgScissor(args.vg, pad, pad, box.size.x - 2 * pad, box.size.y - 2 * pad);
			lit(args.vg);
			nvgRestore(args.vg);
			jxmp::style::vfdGlare(args.vg, box.size);
		}
		TransparentWidget::drawLayer(args, layer);
	}
};
