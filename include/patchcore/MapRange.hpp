/*
 * PatchCore frontend for DISTRHO Cardinal
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * The part of a knob's travel in which another module moves it, for the ring drawn round a mapped knob.
 */

#pragma once

#include <atomic>

namespace rack {
namespace engine {
struct ParamHandle;
}

namespace patchcore {

/** Both 0..1 of the knob's travel; `to` may be lower. They have to live until clearMapRange. */
struct MapRange {
	const std::atomic<float>* from;
	const std::atomic<float>* to;
};

/** Defined in src/override/ParamWidget.cpp. A handle without a range shows the whole travel. */
void setMapRange(const engine::ParamHandle* handle, MapRange range);
void clearMapRange(const engine::ParamHandle* handle);

} // namespace patchcore
} // namespace rack
