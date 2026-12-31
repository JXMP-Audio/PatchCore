/*
 * JXMP Audio modules for PatchCore
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * JX-CONSOLE: the project's main mixer, 4/8/16/32 mono channels with a three-band EQ, two sends, pan, mute,
 * solo and a fader each, two stereo returns, a master fader and two VU meters. At most one per project.
 * The module front only has the meters and the master; the channels are controlled in the Mixer view
 * (double-click the module, or Mixer in the top bar).
 */

#include "ProjectOwner.hpp"
#include "JXMPWidget.hpp"
#include "dsp/Console.hpp"
#include <patchcore/Mixer.hpp>
#include <history.hpp>
#include <ui/MenuOverlay.hpp>
#include <ui/TextField.hpp>

#include <atomic>

namespace {

namespace cs = jxmp::console;
namespace st = jxmp::style;

const NVGcolor kConsoleColor = nvgRGB(0x5b, 0x6e, 0xe1);  // indigo

/** Colours a channel can be given in the Mixer view (0 = the console's own, as before) */
struct ChannelColour {
	const char* name;
	NVGcolor colour;
};
const ChannelColour kChannelColours[] = {
    {"Default", kConsoleColor},           {"Red", nvgRGB(0xe8, 0x48, 0x3c)},    {"Orange", nvgRGB(0xff, 0x8a, 0x1c)},
    {"Yellow", nvgRGB(0xe8, 0xc5, 0x3a)}, {"Green", nvgRGB(0x5d, 0xd1, 0x6a)},  {"Teal", nvgRGB(0x3f, 0xc1, 0xb0)},
    {"Blue", nvgRGB(0x4a, 0x90, 0xe8)},   {"Purple", nvgRGB(0x9a, 0x6c, 0xe8)}, {"Pink", nvgRGB(0xd6, 0x4f, 0x8f)},
    {"Grey", nvgRGB(0x8a, 0x8d, 0x94)},
};
constexpr int kNumChannelColours = sizeof(kChannelColours) / sizeof(kChannelColours[0]);
constexpr size_t kMaxNameLen = 12;

/** At most n UTF-8 characters, never cut inside one */
std::string cutName(const std::string& s, size_t n) {
	size_t i = 0, chars = 0;
	while (i < s.size() && chars < n) {
		const unsigned char c = (unsigned char) s[i];
		i += c < 0x80 ? 1 : c < 0xe0 ? 2 : c < 0xf0 ? 3 : 4;
		++chars;
	}
	return s.substr(0, std::min(i, s.size()));
}
const int kMaxChannels = 32;

/** Solo LEDs are orange, as on hardware consoles */
struct OrangeLight : GrayModuleLightWidget {
	OrangeLight() {
		addBaseColor(nvgRGB(0xff, 0x8a, 0x1c));
	}
};

enum ChannelParam { CH_HIGH, CH_MID, CH_FREQ, CH_LOW, CH_SEND_A, CH_SEND_B, CH_PAN, CH_MUTE, CH_SOLO, CH_FADER, CH_PARAMS };
enum GlobalParam { G_MASTER, G_MASTER_MUTE, G_RETURN_A, G_RETURN_B, G_SEND_A_PRE, G_SEND_B_PRE, G_METER, G_PARAMS };
enum Output { OUT_MAIN_L, OUT_MAIN_R, OUT_SEND_A, OUT_SEND_B, NUM_OUTPUTS };


/** Fader: the value is the travel 0..1, shown in dB. */
struct FaderQuantity : engine::ParamQuantity {
	float getDisplayValue() override {
		return cs::faderDb(getValue());
	}
	void setDisplayValue(float db) override {
		setValue(cs::faderPos(db));
	}
	std::string getDisplayValueString() override {
		const float db = cs::faderDb(getValue());
		return std::isfinite(db) ? string::f("%.1f", db) : "-inf";
	}
};


struct Console : engine::Module {
	const int n;
	/** Read by the UI */
	cs::PeakMeter channelPeak[kMaxChannels];
	cs::Vu vuL, vuR;
	bool active = false;

	/** Blinks the MUTE LEDs of the channels silenced by another channel's solo */
	float blinkPhase = 0.f;
	cs::Biquad eq[kMaxChannels][3];
	cs::KeptFader fader[kMaxChannels], masterFader;
	cs::KeptPan pan[kMaxChannels];
	/** Set in the Mixer view (UI thread): a name on the channel's tape (empty = "CH n") and its colour
	 * (index into kChannelColours, 0 = the console's) */
	std::string names[kMaxChannels];
	/** CLIP: set by the audio thread when a channel (post-fader) or the master side reaches 0 dBFS (10 V), cleared
	 * by a click on its LED */
	std::atomic<bool> clip[kMaxChannels];
	std::atomic<bool> clipL{false}, clipR{false};
	static void flagClip(std::atomic<bool>& f, float v) {
		if (std::fabs(v) >= 10.f && !f.load(std::memory_order_relaxed))
			f.store(true, std::memory_order_relaxed);
	}
	int colours[kMaxChannels] = {};

	std::string channelName(int i) const {
		return names[i].empty() ? string::f("CH %d", i + 1) : names[i];
	}

	/** The jack's tooltip on the back says the name too */
	void nameChanged(int i) {
		if (i < (int) inputInfos.size() && inputInfos[i])
			inputInfos[i]->description = (names[i].empty() ? std::string() : names[i] + ". ") +
			                             string::f("Channel %d input, mono (a polyphonic cable is summed). Controlled in the Mixer view.", i + 1);
	}
	dsp::ClockDivider eqDivider;

	/** The project's console: the first one to run. Others stay silent. One per Rack context (plugin instance). */
	std::atomic<Console*>* const ownerSlot = jxmp::projectOwnerSlot<Console>();
	std::atomic<Console*>& owner() const {
		return *ownerSlot;
	}

	int ch(int channel, int p) const { return channel * CH_PARAMS + p; }
	int global(int p) const { return n * CH_PARAMS + p; }
	/** The MID band's Q, added later: after all other params, so the ids of the older ones stay */
	int qParam(int channel) const { return n * CH_PARAMS + G_PARAMS + channel; }
	/** Q = kQMin * (kQMax / kQMin)^knob; the default knob gives the 0.7 the console always had */
	static constexpr float kQMin = 0.3f, kQMax = 8.f;
	static float qOf(float knob) { return kQMin * std::pow(kQMax / kQMin, math::clamp(knob, 0.f, 1.f)); }
	static float qDefault() { return std::log(0.7f / kQMin) / std::log(kQMax / kQMin); }
	int returnInput(int ret, int side) const { return n + ret * 2 + side; }
	int muteLight(int channel) const { return channel; }
	int soloLight(int channel) const { return n + channel; }
	int masterMuteLight() const { return 2 * n; }

	explicit Console(int channels) : n(channels) {
		for (std::atomic<bool>& c : clip)
			c.store(false);
		config(n * CH_PARAMS + G_PARAMS + n, n + 4, NUM_OUTPUTS, 2 * n + 1);
		for (int i = 0; i < n; ++i) {
			const int c = i + 1;
			configParam(ch(i, CH_HIGH), -15.f, 15.f, 0.f, string::f("Ch %d high (8 kHz shelf)", c), " dB");
			configParam(ch(i, CH_MID), -15.f, 15.f, 0.f, string::f("Ch %d mid", c), " dB");
			configParam(ch(i, CH_FREQ), 0.f, 1.f, 0.5f, string::f("Ch %d mid frequency", c), " Hz", 25.f, 200.f);
			configParam(qParam(i), 0.f, 1.f, qDefault(), string::f("Ch %d mid Q (low: wide, high: narrow)", c), "", kQMax / kQMin, kQMin);
			configParam(ch(i, CH_LOW), -15.f, 15.f, 0.f, string::f("Ch %d low (100 Hz shelf)", c), " dB");
			configParam(ch(i, CH_SEND_A), 0.f, 1.f, 0.f, string::f("Ch %d send A", c), "%", 0.f, 100.f);
			configParam(ch(i, CH_SEND_B), 0.f, 1.f, 0.f, string::f("Ch %d send B", c), "%", 0.f, 100.f);
			configParam(ch(i, CH_PAN), -1.f, 1.f, 0.f, string::f("Ch %d pan", c), "%", 0.f, 100.f);
			configSwitch(ch(i, CH_MUTE), 0.f, 1.f, 0.f, string::f("Ch %d mute", c), {"On", "Muted"});
			configSwitch(ch(i, CH_SOLO), 0.f, 1.f, 0.f, string::f("Ch %d solo", c), {"Off", "Solo"});
			configParam<FaderQuantity>(ch(i, CH_FADER), 0.f, 1.f, 0.75f, string::f("Ch %d fader", c), " dB");
			configInput(i, string::f("In %d", c))->description =
			    string::f("Channel %d input, mono (a polyphonic cable is summed). Controlled in the Mixer view.", c);
		}
		configParam<FaderQuantity>(global(G_MASTER), 0.f, 1.f, 0.75f, "Master fader", " dB");
		configSwitch(global(G_MASTER_MUTE), 0.f, 1.f, 0.f, "Master mute", {"On", "Muted"});
		configParam(global(G_RETURN_A), 0.f, 1.f, 1.f, "Return A level", "%", 0.f, 100.f);
		configParam(global(G_RETURN_B), 0.f, 1.f, 1.f, "Return B level", "%", 0.f, 100.f);
		configSwitch(global(G_SEND_A_PRE), 0.f, 1.f, 0.f, "Send A", {"Post-fader", "Pre-fader"});
		configSwitch(global(G_SEND_B_PRE), 0.f, 1.f, 0.f, "Send B", {"Post-fader", "Pre-fader"});
		std::vector<std::string> sources = {"Master (post-fader)"};
		for (int i = 0; i < n; ++i)
			sources.push_back(string::f("Channel %d (post-fader)", i + 1));
		configSwitch(global(G_METER), 0.f, (float) n, 0.f, "VU meter source", sources);
		for (int r = 0; r < 2; ++r) {
			const char ab = 'A' + r;
			configInput(returnInput(r, 0), string::f("Ret %c L", ab))->description =
			    string::f("Return %c left, e.g. from an effect fed by SEND %c. Mixed into the master.", ab, ab);
			configInput(returnInput(r, 1), string::f("Ret %c R", ab))->description =
			    string::f("Return %c right. Unpatched: the left return is used for both sides.", ab);
		}
		configOutput(OUT_MAIN_L, "Main L")->description = "Stereo master, left.";
		configOutput(OUT_MAIN_R, "Main R")->description = "Stereo master, right.";
		configOutput(OUT_SEND_A, "Send A")->description = "Mono effect send A: the channels × their SEND A (pre- or post-fader).";
		configOutput(OUT_SEND_B, "Send B")->description = "Mono effect send B: the channels × their SEND B (pre- or post-fader).";
		eqDivider.setDivision(32);
		// Randomize would throw the whole mix around (master to +6 dB, mutes, solos): the console keeps its settings
		for (engine::ParamQuantity* const q : paramQuantities)
			q->randomizeEnabled = false;

		Console* expected = nullptr;
		owner().compare_exchange_strong(expected, this);
	}

	/** The RMS level in dBFS of a sine that reads 0 VU */
	float vuRef() const { return vuL.refDbfs; }
	void setVuRef(float ref) { vuL.refDbfs = vuR.refDbfs = ref; }

	json_t* dataToJson() override {
		json_t* const rootJ = json_object();
		json_object_set_new(rootJ, "vuRef", json_real(vuRef()));
		json_t* const namesJ = json_array();
		json_t* const coloursJ = json_array();
		for (int i = 0; i < n; ++i) {
			json_array_append_new(namesJ, json_string(names[i].c_str()));
			json_array_append_new(coloursJ, json_integer(colours[i]));
		}
		json_object_set_new(rootJ, "names", namesJ);
		json_object_set_new(rootJ, "colours", coloursJ);
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		if (json_t* const j = json_object_get(rootJ, "vuRef"))
			setVuRef(math::clamp((float) json_number_value(j), -24.f, 0.f));
		json_t* const namesJ = json_object_get(rootJ, "names");
		json_t* const coloursJ = json_object_get(rootJ, "colours");
		for (int i = 0; i < n; ++i) {
			const char* const s = json_string_value(json_array_get(namesJ, i));  // null-safe for a missing array
			names[i] = s ? cutName(s, kMaxNameLen) : "";
			colours[i] = math::clamp((int) json_integer_value(json_array_get(coloursJ, i)), 0, kNumChannelColours - 1);
			nameChanged(i);
		}
	}

	~Console() {
		Console* expected = this;
		owner().compare_exchange_strong(expected, nullptr);
	}

	/** True when this is the project's console (takes over when the first one was removed). */
	bool claim() {
		Console* expected = nullptr;
		owner().compare_exchange_strong(expected, this);
		return owner().load() == this;
	}

	float param(int id) { return params[id].getValue(); }

	/** Initialize (Ctrl+I): names and colours go back to CH n and the console's colour, like the knobs */
	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		for (int i = 0; i < n; ++i) {
			names[i].clear();
			colours[i] = 0;
			nameChanged(i);
		}
	}

	void process(const ProcessArgs& args) override {
		active = claim();
		if (!active) {
			for (int o = 0; o < NUM_OUTPUTS; ++o)
				outputs[o].setVoltage(0.f);
			return;
		}
		const float dt = args.sampleTime;
		const bool updateEq = eqDivider.process();
		const int meter = (int) std::round(param(global(G_METER)));
		const bool preA = param(global(G_SEND_A_PRE)) > 0.5f, preB = param(global(G_SEND_B_PRE)) > 0.5f;

		bool anySolo = false;
		for (int i = 0; i < n; ++i)
			anySolo = anySolo || param(ch(i, CH_SOLO)) > 0.5f;
		blinkPhase += dt * 2.f;
		if (blinkPhase >= 1.f)
			blinkPhase -= 1.f;
		const bool blinkOn = blinkPhase < 0.5f;

		float left = 0.f, right = 0.f, sendA = 0.f, sendB = 0.f;
		for (int i = 0; i < n; ++i) {
			const bool mute = param(ch(i, CH_MUTE)) > 0.5f, solo = param(ch(i, CH_SOLO)) > 0.5f;
			// MUTE: steady red when muted, blinking red when another channel's solo silences this one
			lights[muteLight(i)].setBrightness(mute ? 1.f : anySolo && !solo && blinkOn ? 0.85f : 0.f);
			lights[soloLight(i)].setBrightness(solo);
			if (updateEq) {
				eq[i][0].setLowShelf(args.sampleRate, 100.f, param(ch(i, CH_LOW)));
				eq[i][1].setPeak(args.sampleRate, cs::midFreq(param(ch(i, CH_FREQ))), qOf(param(qParam(i))), param(ch(i, CH_MID)));
				eq[i][2].setHighShelf(args.sampleRate, 8000.f, param(ch(i, CH_HIGH)));
			}
			float post = 0.f;
			if (inputs[i].isConnected()) {
				float x = inputs[i].getVoltageSum();
				for (int b = 0; b < 3; ++b)
					x = eq[i][b].process(x);
				const float pre = cs::audible(mute, solo, anySolo) ? x : 0.f;
				post = pre * fader[i].gain(param(ch(i, CH_FADER)));
				sendA += param(ch(i, CH_SEND_A)) * (preA ? pre : post);
				sendB += param(ch(i, CH_SEND_B)) * (preB ? pre : post);
				pan[i].set(param(ch(i, CH_PAN)));
				left += post * pan[i].left;
				right += post * pan[i].right;
			}
			channelPeak[i].process(post, dt);
			flagClip(clip[i], post);
			// VU source = this channel: its own post-fader signal (after EQ, mute and fader, before the pan and
			// the master) on both needles
			if (meter == i + 1) {
				vuL.process(post, dt);
				vuR.process(post, dt);
			}
		}

		for (int r = 0; r < 2; ++r) {
			float l = inputs[returnInput(r, 0)].getVoltageSum();
			float rr = inputs[returnInput(r, 1)].isConnected() ? inputs[returnInput(r, 1)].getVoltageSum() : l;
			if (!std::isfinite(l))
				l = 0.f;
			if (!std::isfinite(rr))
				rr = 0.f;
			const float g = param(global(r == 0 ? G_RETURN_A : G_RETURN_B));
			left += l * g;
			right += rr * g;
		}

		const bool masterMute = param(global(G_MASTER_MUTE)) > 0.5f;
		lights[masterMuteLight()].setBrightness(masterMute);
		const float mg = masterMute ? 0.f : masterFader.gain(param(global(G_MASTER)));
		flagClip(clipL, left * mg);
		flagClip(clipR, right * mg);
		const float outL = math::clamp(left * mg, -12.f, 12.f), outR = math::clamp(right * mg, -12.f, 12.f);
		outputs[OUT_MAIN_L].setVoltage(outL);
		outputs[OUT_MAIN_R].setVoltage(outR);
		outputs[OUT_SEND_A].setVoltage(math::clamp(sendA, -12.f, 12.f));
		outputs[OUT_SEND_B].setVoltage(math::clamp(sendB, -12.f, 12.f));
		// VU source = master: the stereo master after the master fader and mute
		if (meter == 0) {
			vuL.process(outL, dt);
			vuR.process(outR, dt);
		}
	}
};

template <int N>
struct ConsoleN : Console {
	ConsoleN() : Console(N) {}
};


// ---------------------------------------------------------------------------------------------------------
// Shared widgets

/** Analogue VU meter: backlit cream face, −20..+3 scale with a red zone, black needle. */
struct VuMeter : widget::TransparentWidget {
	Console* module = nullptr;
	bool right = false;

	void draw(const DrawArgs& args) override {
		NVGcontext* const vg = args.vg;
		const float w = box.size.x, h = box.size.y;

		// Bezel and backlit face
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, w, h, 3.f);
		nvgFillColor(vg, nvgRGB(0x0e, 0x0e, 0x10));
		nvgFill(vg);
		const float b = std::max(2.f, w * 0.03f);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, b, b, w - 2 * b, h - 2 * b, 2.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, 0, b, 0, h - b, nvgRGB(0xf6, 0xea, 0xc6), nvgRGB(0xe0, 0xcb, 0x95)));
		nvgFill(vg);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, b, b, w - 2 * b, h - 2 * b, 2.f);
		nvgFillPaint(vg, nvgRadialGradient(vg, w / 2, h * 0.95f, h * 0.1f, h * 0.9f, nvgRGBAf(1.f, 0.86f, 0.45f, 0.35f), nvgRGBAf(1.f, 0.86f, 0.45f, 0.f)));
		nvgFill(vg);

		// Scale on an arc around the pivot below the face
		const math::Vec pivot(w / 2, h * 1.02f);
		const float radius = h * 0.7f;
		const float a0 = -0.8f, a1 = 0.8f;  // radians from straight up
		const NVGcolor ink = nvgRGB(0x2a, 0x24, 0x1c), red = nvgRGB(0xc8, 0x30, 0x28);
		auto at = [&](float t, float r) {
			const float a = a0 + (a1 - a0) * t - (float) M_PI / 2;
			return math::Vec(pivot.x + std::cos(a) * r, pivot.y + std::sin(a) * r);
		};
		// Red arc from 0 VU up
		nvgBeginPath(vg);
		nvgArc(vg, pivot.x, pivot.y, radius, a0 + (a1 - a0) * cs::vuNeedle(0.f) - (float) M_PI / 2, a1 - (float) M_PI / 2, NVG_CW);
		nvgStrokeWidth(vg, std::max(1.5f, h * 0.035f));
		nvgStrokeColor(vg, red);
		nvgStroke(vg);
		nvgBeginPath(vg);
		nvgArc(vg, pivot.x, pivot.y, radius, a0 - (float) M_PI / 2, a0 + (a1 - a0) * cs::vuNeedle(0.f) - (float) M_PI / 2, NVG_CW);
		nvgStrokeWidth(vg, 0.8f);
		nvgStrokeColor(vg, ink);
		nvgStroke(vg);
		const float marks[] = {-20.f, -10.f, -7.f, -5.f, -3.f, -2.f, -1.f, 0.f, 1.f, 2.f, 3.f};
		const float fs = std::max(5.f, h * 0.12f);
		for (const float m : marks) {
			const float t = cs::vuNeedle(m);
			// Numbers where they have room: the low end is compressed on a voltage-linear scale
			const bool labelled = m == -20.f || m == -10.f || m == -5.f || m == 0.f || m == 3.f;
			nvgBeginPath(vg);
			const math::Vec p0 = at(t, radius), p1 = at(t, radius + h * (labelled ? 0.1f : 0.06f));
			nvgMoveTo(vg, p0.x, p0.y);
			nvgLineTo(vg, p1.x, p1.y);
			nvgStrokeWidth(vg, labelled ? 1.f : 0.7f);
			nvgStrokeColor(vg, m > 0.f ? red : ink);
			nvgStroke(vg);
			if (labelled) {
				const std::string s = m > 0.f ? string::f("+%d", (int) m) : string::f("%d", (int) -m);
				st::text(vg, at(t, radius + h * 0.19f), s, fs, m > 0.f ? red : ink, st::FONT_NUMBER, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.f);
			}
		}
		st::text(vg, math::Vec(w / 2, h * 0.62f), "VU", std::max(6.f, h * 0.16f), ink, st::FONT_TITLE, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.5f);
		st::text(vg, math::Vec(b + h * 0.12f, h - b - h * 0.1f), right ? "R" : "L", fs, ink, st::FONT_LABEL, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.f);
		// The reference: which level reads 0 VU
		const float ref = module ? module->vuRef() : cs::kVuRefRack;
		st::text(vg, math::Vec(w - b - h * 0.08f, h - b - h * 0.1f), string::f("0 VU = %.0f dBFS", ref), fs * 0.75f, ink,
		         st::FONT_LABEL, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, 0.f);

		// Needle, clipped to the face
		const float level = module ? (right ? module->vuR.vu() : module->vuL.vu()) : -60.f;
		nvgSave(vg);
		nvgScissor(vg, b, b, w - 2 * b, h - 2 * b);
		const math::Vec tip = at(cs::vuNeedle(level), radius + h * 0.08f), base = at(cs::vuNeedle(level), h * 0.22f);
		nvgBeginPath(vg);
		nvgMoveTo(vg, base.x + 0.8f, base.y + 1.2f);
		nvgLineTo(vg, tip.x + 0.8f, tip.y + 1.2f);
		nvgStrokeWidth(vg, 1.2f);
		nvgStrokeColor(vg, nvgRGBAf(0, 0, 0, 0.18f));
		nvgStroke(vg);
		nvgBeginPath(vg);
		nvgMoveTo(vg, base.x, base.y);
		nvgLineTo(vg, tip.x, tip.y);
		nvgStrokeWidth(vg, 1.1f);
		nvgStrokeColor(vg, nvgRGB(0x12, 0x12, 0x12));
		nvgStroke(vg);
		nvgRestore(vg);

		// Glass
		nvgBeginPath(vg);
		nvgRoundedRect(vg, b, b, w - 2 * b, (h - 2 * b) * 0.45f, 2.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, 0, b, 0, b + h * 0.45f, nvgRGBAf(1, 1, 1, 0.22f), nvgRGBAf(1, 1, 1, 0.f)));
		nvgFill(vg);
	}
};

/** Fader with a dB scale on the left of the slot and a grey cap with a white grip line. */
struct Fader : app::SliderKnob {
	float capHeight = 18.f;
	NVGcolor capColor = nvgRGB(0x80, 0x83, 0x89);

	Fader() {
		minAngle = 0.f;
		maxAngle = 2.f * (float) M_PI;  // makes the drag range ratio 1, see Knob::onDragMove
	}

	float travel() const { return box.size.y - capHeight; }

	void onDragStart(const DragStartEvent& e) override {
		// The cap follows the mouse: the whole travel in as many screen pixels
		speed = 1.f / std::max(1e-6f, settings::knobLinearSensitivity * travel() * getAbsoluteZoom());
		app::SliderKnob::onDragStart(e);
	}
	void onDragEnd(const DragEndEvent& e) override {
		app::SliderKnob::onDragEnd(e);
		speed = 1.f;
	}

	void draw(const DrawArgs& args) override {
		NVGcontext* const vg = args.vg;
		const float w = box.size.x, h = box.size.y;
		const float slotX = w * 0.62f;
		engine::ParamQuantity* const pq = getParamQuantity();
		const float pos = pq ? pq->getValue() : 0.75f;
		auto yOf = [&](float p) { return capHeight / 2 + (1.f - p) * travel(); };

		// Scale
		const float dbs[] = {6.f, 0.f, -5.f, -10.f, -20.f, -40.f};
		const float fs = math::clamp(w * 0.12f, 5.5f, 8.f);
		for (const float db : dbs) {
			const float y = yOf(cs::faderPos(db));
			// A short fader shows the numbers at +6, 0, −20 and off only; the other marks are ticks
			const bool number = travel() >= 150.f || db == 6.f || db == 0.f || db == -20.f;
			nvgBeginPath(vg);
			nvgMoveTo(vg, slotX - w * 0.2f, y);
			nvgLineTo(vg, slotX - w * 0.1f, y);
			nvgStrokeWidth(vg, db == 0.f ? 1.2f : 0.8f);
			nvgStrokeColor(vg, db == 0.f ? st::legend() : st::legendDim());
			nvgStroke(vg);
			if (number)
				st::text(vg, math::Vec(slotX - w * 0.26f, y), db > 0.f ? string::f("+%d", (int) db) : string::f("%d", (int) db), fs,
			         db == 0.f ? st::legend() : st::legendDim(), st::FONT_NUMBER, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, 0.f);
		}
		st::text(vg, math::Vec(slotX - w * 0.26f, yOf(0.f)), "\xE2\x88\x9E", fs, st::legendDim(), st::FONT_NUMBER, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, 0.f);

		// Slot
		nvgBeginPath(vg);
		nvgRoundedRect(vg, slotX - 2.f, capHeight / 2 - 2.f, 4.f, travel() + 4.f, 2.f);
		nvgFillColor(vg, nvgRGB(0x05, 0x05, 0x06));
		nvgFill(vg);

		// Cap
		const float cy = yOf(pos), cw = std::min(w * 0.62f, 26.f);
		const math::Rect cap(slotX - cw / 2, cy - capHeight / 2, cw, capHeight);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, cap.pos.x + 1.f, cap.pos.y + 2.5f, cap.size.x, cap.size.y, 2.f);
		nvgFillColor(vg, nvgRGBAf(0, 0, 0, 0.45f));
		nvgFill(vg);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, RECT_ARGS(cap), 2.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, 0, cap.pos.y, 0, cap.pos.y + cap.size.y, color::plus(capColor, nvgRGBf(0.1f, 0.1f, 0.1f)),
		                                   color::mult(capColor, 0.55f)));
		nvgFill(vg);
		nvgStrokeWidth(vg, 0.7f);
		nvgStrokeColor(vg, nvgRGB(0x16, 0x16, 0x18));
		nvgStroke(vg);
		for (const float dy : {-capHeight * 0.3f, capHeight * 0.3f}) {
			nvgBeginPath(vg);
			nvgMoveTo(vg, cap.pos.x + 2.f, cy + dy);
			nvgLineTo(vg, cap.pos.x + cap.size.x - 2.f, cy + dy);
			nvgStrokeWidth(vg, 0.6f);
			nvgStrokeColor(vg, nvgRGBAf(0, 0, 0, 0.35f));
			nvgStroke(vg);
		}
		nvgBeginPath(vg);
		nvgMoveTo(vg, cap.pos.x + 1.5f, cy);
		nvgLineTo(vg, cap.pos.x + cap.size.x - 1.5f, cy);
		nvgStrokeWidth(vg, 1.4f);
		nvgStrokeColor(vg, nvgRGB(0xf2, 0xf2, 0xf2));
		nvgStroke(vg);
	}
};

/** Vertical LED bar of a channel's peak level in dBFS (10 V = 0 dBFS), 3 dB per LED from −45 up: green, yellow from
−6, and only the top LED red: 0 dBFS, clipping at the interface. The held peak stays lit for 1.5 s. Its own dBFS
scale on the right, so it is not read against the fader's dB numbers. */
/** CLIP LED: lit once the signal reached 0 dBFS and stays lit until clicked */
struct ClipLed : widget::OpaqueWidget {
	std::atomic<bool>* flag = nullptr;

	void draw(const DrawArgs& args) override {
		NVGcontext* const vg = args.vg;
		const bool on = flag && flag->load(std::memory_order_relaxed);
		const float r = std::min(box.size.x, box.size.y) / 2;
		const math::Vec c = box.size.div(2);
		if (on) {
			nvgBeginPath(vg);
			nvgCircle(vg, c.x, c.y, r * 2.f);
			nvgFillPaint(vg, nvgRadialGradient(vg, c.x, c.y, r * 0.5f, r * 2.f, nvgRGBA(0xff, 0x30, 0x20, 0x90), nvgRGBA(0xff, 0x30, 0x20, 0)));
			nvgFill(vg);
		}
		nvgBeginPath(vg);
		nvgCircle(vg, c.x, c.y, r);
		nvgFillColor(vg, on ? nvgRGB(0xff, 0x3a, 0x2a) : nvgRGB(0x3a, 0x14, 0x12));
		nvgFill(vg);
		nvgStrokeWidth(vg, 0.6f);
		nvgStrokeColor(vg, nvgRGBA(0, 0, 0, 0xa0));
		nvgStroke(vg);
	}

	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			if (flag)
				flag->store(false);
			e.consume(this);
		}
	}
};

ClipLed* makeClipLed(std::atomic<bool>* flag, math::Vec centre, float size) {
	ClipLed* const l = new ClipLed;
	l->flag = flag;
	l->box = math::Rect(centre.minus(math::Vec(size, size).div(2)), math::Vec(size, size));
	return l;
}

struct LedMeter : widget::TransparentWidget {
	Console* module = nullptr;
	int channel = 0;

	void draw(const DrawArgs& args) override {
		NVGcontext* const vg = args.vg;
		const int leds = 16;
		const float level = module ? module->channelPeak[channel].db() : -60.f;
		const float hold = module ? module->channelPeak[channel].holdDb() : -60.f;
		const float gap = 1.5f, lh = (box.size.y - gap * (leds - 1)) / leds;
		for (int i = 0; i < leds; ++i) {
			const float db = -45.f + 3.f * i;  // −45 .. 0 dBFS
			const bool next = i + 1 < leds && hold >= db + 3.f;
			const bool on = level >= db || (hold >= db && !next);
			NVGcolor c = db >= 0.f ? nvgRGB(0xe8, 0x3a, 0x30) : db >= -6.f ? nvgRGB(0xf0, 0xc0, 0x30) : nvgRGB(0x3c, 0xd0, 0x6e);
			if (!on)
				c = color::mult(c, 0.18f);
			nvgBeginPath(vg);
			nvgRect(vg, 0, box.size.y - (i + 1) * lh - i * gap, box.size.x, lh);
			nvgFillColor(vg, c);
			nvgFill(vg);
		}
		// dBFS scale to the right of the LEDs
		const int labelled[] = {15, 13, 11, 9, 5, 0};  // 0, −6, −12, −18, −30, −45 dBFS
		for (const int i : labelled) {
			const float y = box.size.y - (i + 1) * lh - i * gap + lh / 2;
			const int db = -45 + 3 * i;
			st::text(vg, math::Vec(box.size.x + 2.f, y), db == 0 ? "0" : string::f("%d", db), 6.f, st::legendDim(), st::FONT_NUMBER,
			         NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 0.f);
		}
	}
};

/** Text of the VU meter source, on a small VFD in the console colour. */
struct SourceReadout : widget::TransparentWidget {
	Console* module = nullptr;
	float fontSize = 9.f;

	void draw(const DrawArgs& args) override {
		NVGcontext* const vg = args.vg;
		const NVGcolor lit = st::vfdTint(kConsoleColor);
		st::vfdWindow(vg, box.size, lit);
		std::string s = "MASTER";
		if (module) {
			const int m = (int) std::round(module->params[module->global(G_METER)].getValue());
			if (m > 0)
				s = string::f("CH %02d", m);
		}
		st::vfdText(vg, box.size.div(2), s, fontSize, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, lit);
		st::vfdGlare(vg, box.size);
	}
};

st::Knob* makeKnob(Console* module, int paramId, math::Vec centerPx, float diameterMm, NVGcolor cap) {
	st::Knob* const k = createParam<st::Knob>(math::Vec(), module, paramId);
	k->setDiameter(diameterMm);
	k->cap = cap;
	k->box.pos = centerPx.minus(k->box.size.div(2));
	return k;
}

const NVGcolor kCapWhite = nvgRGB(0xe8, 0xe6, 0xe0), kCapGrey = nvgRGB(0x7c, 0x80, 0x88), kCapBlack = nvgRGB(0x26, 0x27, 0x2a);


/** Divider line with a title in the console colour cut into it, as on the module panels. */
void sectionLine(NVGcontext* vg, float x0, float x1, float y, const char* title) {
	float tw = 0.f;
	std::shared_ptr<window::Font> f = st::font(st::FONT_LABEL);
	if (f && title && *title) {
		nvgFontFaceId(vg, f->handle);
		nvgFontSize(vg, 8.f);
		nvgTextLetterSpacing(vg, 1.2f);
		float bounds[4];
		tw = nvgTextBounds(vg, 0, 0, title, nullptr, bounds);
	}
	const float tx = x0 + 4.f;
	nvgBeginPath(vg);
	if (tw > 0.f) {
		nvgMoveTo(vg, x0, y);
		nvgLineTo(vg, tx - 3.f, y);
		nvgMoveTo(vg, tx + tw + 3.f, y);
	}
	else {
		nvgMoveTo(vg, x0, y);
	}
	nvgLineTo(vg, x1, y);
	nvgStrokeWidth(vg, 0.8f);
	nvgStrokeColor(vg, st::line());
	nvgStroke(vg);
	if (tw > 0.f)
		st::text(vg, math::Vec(tx, y), title, 8.f, kConsoleColor, st::FONT_LABEL, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, 1.2f);
}

/** Ticks around a knob: eleven marks, longer at both ends and the centre. */
void knobScale(NVGcontext* vg, math::Vec c, float radius) {
	const float a0 = -0.83f * M_PI, a1 = 0.83f * M_PI;
	for (int i = 0; i <= 10; ++i) {
		const bool major = i == 0 || i == 5 || i == 10;
		const float a = a0 + (a1 - a0) * i / 10.f - M_PI / 2;
		const float r0 = radius + 1.5f, r1 = r0 + (major ? 3.5f : 2.f);
		nvgBeginPath(vg);
		nvgMoveTo(vg, c.x + std::cos(a) * r0, c.y + std::sin(a) * r0);
		nvgLineTo(vg, c.x + std::cos(a) * r1, c.y + std::sin(a) * r1);
		nvgStrokeWidth(vg, major ? 1.f : 0.7f);
		nvgStrokeColor(vg, major ? st::legend() : st::legendDim());
		nvgStroke(vg);
	}
}

/** Square rubber button that lights up as a whole (MUTE, SOLO), with its legend printed on it. */
struct RubberButton : app::Switch {
	Console* console = nullptr;
	int lightId = 0;
	NVGcolor lit = nvgRGB(0xe8, 0x3a, 0x30);
	std::string legend;

	float brightness() {
		return console ? math::clamp(console->lights[lightId].getBrightness(), 0.f, 1.f) : 0.f;
	}

	void draw(const DrawArgs& args) override {
		NVGcontext* const vg = args.vg;
		const math::Rect r = box.zeroPos();
		const float b = brightness();
		nvgBeginPath(vg);
		nvgRoundedRect(vg, r.pos.x + 0.8f, r.pos.y + 1.6f, r.size.x, r.size.y, 3.f);
		nvgFillColor(vg, nvgRGBAf(0, 0, 0, 0.5f));
		nvgFill(vg);
		const NVGcolor offTop = nvgRGB(0x3c, 0x3e, 0x43), offBottom = nvgRGB(0x1e, 0x1f, 0x22);
		const NVGcolor top = color::lerp(offTop, color::plus(lit, nvgRGBf(0.12f, 0.12f, 0.12f)), b);
		const NVGcolor bottom = color::lerp(offBottom, color::mult(lit, 0.7f), b);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, RECT_ARGS(r), 3.f);
		nvgFillPaint(vg, nvgLinearGradient(vg, 0, 0, 0, r.size.y, top, bottom));
		nvgFill(vg);
		nvgStrokeWidth(vg, 0.7f);
		nvgStrokeColor(vg, nvgRGB(0x0a, 0x0a, 0x0b));
		nvgStroke(vg);
		// Soft top highlight of the rubber
		nvgBeginPath(vg);
		nvgRoundedRect(vg, r.pos.x + 1.5f, r.pos.y + 1.f, r.size.x - 3.f, r.size.y * 0.4f, 2.f);
		nvgFillColor(vg, nvgRGBAf(1, 1, 1, 0.06f + 0.1f * b));
		nvgFill(vg);
		st::text(vg, r.getCenter(), legend, std::min(9.f, r.size.y * 0.55f), b > 0.4f ? nvgRGB(0x1a, 0x12, 0x10) : st::legend(), st::FONT_LABEL,
		         NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.5f);
	}

	void drawLayer(const DrawArgs& args, int layer) override {
		app::Switch::drawLayer(args, layer);
		const float b = brightness();
		if (layer != 1 || b <= 0.f)
			return;
		NVGcontext* const vg = args.vg;
		const math::Vec c = box.size.div(2);
		const float rr = box.size.x * 0.9f;
		nvgBeginPath(vg);
		nvgRect(vg, c.x - rr, c.y - rr, 2 * rr, 2 * rr);
		nvgFillPaint(vg, nvgRadialGradient(vg, c.x, c.y, box.size.y * 0.3f, rr, color::alpha(lit, 0.35f * b), color::alpha(lit, 0.f)));
		nvgFill(vg);
	}
};

RubberButton* makeButton(Console* module, int paramId, int lightId, math::Vec centerPx, math::Vec sizePx, NVGcolor lit,
                         const char* legend) {
	RubberButton* const b = createParam<RubberButton>(math::Vec(), module, paramId);
	b->console = module;
	b->lightId = lightId;
	b->lit = lit;
	b->legend = legend;
	b->box.size = sizePx;
	b->box.pos = centerPx.minus(sizePx.div(2));
	return b;
}

const NVGcolor kMuteRed = nvgRGB(0xe8, 0x3a, 0x30), kSoloOrange = nvgRGB(0xff, 0x8a, 0x1c);


// ---------------------------------------------------------------------------------------------------------
// Mixer view content

const float kStripW = 72.f, kMasterW = 300.f, kDesignH = 640.f;
const float kEqPairDx = 17.f;  // FREQ and Q: this far left and right of the strip's centre

/** Background and legends of one channel strip, its controls are children. */
struct Strip : widget::Widget {
	Console* module = nullptr;
	int channel = 0;
	uint32_t seed = 1;
	/** Knob centres and radii, for their scales */
	std::vector<std::pair<math::Vec, float>> knobs;

	void draw(const DrawArgs& args) override {
		NVGcontext* const vg = args.vg;
		const float w = box.size.x, cx = w / 2;
		nvgBeginPath(vg);
		nvgRect(vg, 0, 0, w, box.size.y);
		nvgFillColor(vg, channel % 2 ? st::panel() : color::plus(st::panel(), nvgRGBf(0.012f, 0.012f, 0.012f)));
		nvgFill(vg);
		st::patina(vg, box.size, seed, false);  // mixer view strips have no screws
		nvgBeginPath(vg);
		nvgMoveTo(vg, w - 0.5f, 0);
		nvgLineTo(vg, w - 0.5f, box.size.y);
		nvgStrokeWidth(vg, 1.f);
		nvgStrokeColor(vg, nvgRGB(0x12, 0x13, 0x15));
		nvgStroke(vg);

		// Scribble strip: a strip of cream tape with the channel name
		nvgSave(vg);
		nvgTranslate(vg, cx, 15.f);
		nvgRotate(vg, ((seed % 7) - 3.f) * 0.006f);
		const math::Rect tape(-w / 2 + 6.f, -9.f, w - 12.f, 18.f);
		nvgBeginPath(vg);
		nvgRect(vg, RECT_ARGS(tape));
		// A coloured channel: the tape takes a tint of its colour
		const int ci = module ? module->colours[channel] : 0;
		const NVGcolor colour = kChannelColours[ci].colour;
		NVGcolor tapeTop = nvgRGB(0xf1, 0xe8, 0xcf), tapeBottom = nvgRGB(0xdc, 0xd0, 0xb0);
		if (ci != 0) {
			tapeTop = nvgLerpRGBA(tapeTop, colour, 0.35f);
			tapeBottom = nvgLerpRGBA(tapeBottom, colour, 0.35f);
		}
		nvgFillPaint(vg, nvgLinearGradient(vg, 0, tape.pos.y, 0, tape.pos.y + tape.size.y, tapeTop, tapeBottom));
		nvgFill(vg);
		nvgStrokeWidth(vg, 0.5f);
		nvgStrokeColor(vg, nvgRGBAf(0, 0, 0, 0.35f));
		nvgStroke(vg);
		// The name, smaller when it is long, so it stays on the tape
		const std::string name = module ? module->channelName(channel) : string::f("CH %d", channel + 1);
		float size = 10.f;
		if (std::shared_ptr<window::Font> f = st::font(st::FONT_TITLE)) {
			nvgFontFaceId(vg, f->handle);
			nvgFontSize(vg, size);
			nvgTextLetterSpacing(vg, 0.6f);
			const float tw = nvgTextBounds(vg, 0, 0, name.c_str(), nullptr, nullptr);
			if (tw > tape.size.x - 6.f)
				size = std::max(6.f, size * (tape.size.x - 6.f) / tw);
		}
		st::text(vg, math::Vec(0, 0.5f), name, size, nvgRGB(0x2a, 0x26, 0x20), st::FONT_TITLE, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.6f);
		nvgRestore(vg);
		nvgBeginPath(vg);
		nvgRect(vg, 6.f, 28.f, w - 12.f, 2.5f);
		nvgFillColor(vg, colour);
		nvgFill(vg);

		const struct { float y; const char* text; } labels[] = {
		    {48.f, "HIGH"}, {90.f, "MID"}, {172.f, "LOW"}, {234.f, "SEND A"}, {276.f, "SEND B"}, {336.f, "PAN"},
		};
		for (const auto& l : labels)
			st::text(vg, math::Vec(cx, l.y), l.text, 8.f, st::legend(), st::FONT_LABEL, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.6f);
		// The MID band's frequency and width, side by side
		st::text(vg, math::Vec(cx - kEqPairDx, 132.f), "FREQ", 8.f, st::legend(), st::FONT_LABEL, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.6f);
		st::text(vg, math::Vec(cx + kEqPairDx, 132.f), "Q", 8.f, st::legend(), st::FONT_LABEL, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.6f);
		sectionLine(vg, 4.f, w - 4.f, 38.f, "EQ");
		sectionLine(vg, 4.f, w - 4.f, 222.f, "SENDS");
		sectionLine(vg, 4.f, w - 4.f, 322.f, "PAN");
		sectionLine(vg, 4.f, w - 4.f, 404.f, "");
		for (const std::pair<math::Vec, float>& k : knobs)
			knobScale(vg, k.first, k.second);
		Widget::draw(args);
	}

	bool onTape(math::Vec p) const {
		return p.y < 31.f;
	}

	// The tape: double-click or right-click opens the channel's menu (name, colour)
	void onButton(const ButtonEvent& e) override {
		Widget::onButton(e);
		if (e.isConsumed() || e.action != GLFW_PRESS || !onTape(e.pos))
			return;
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT)
			channelMenu();
		// A left press is taken too: the double click then comes here
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT || e.button == GLFW_MOUSE_BUTTON_LEFT)
			e.consume(this);
	}

	void onDoubleClick(const DoubleClickEvent& e) override {
		channelMenu();
		e.consume(this);
	}

	/** One step for Ctrl+Z around a change of the name or colour */
	static void change(Console* m, const std::function<void()>& f, const char* what) {
		history::ModuleChange* const h = new history::ModuleChange;
		h->name = what;
		h->moduleId = m->id;
		h->oldModuleJ = m->toJson();
		f();
		h->newModuleJ = m->toJson();
		APP->history->push(h);
	}

	struct NameEntry : ui::TextField {
		Console* module = nullptr;
		int channel = 0;
		void apply() {
			const std::string name = cutName(string::trim(text), kMaxNameLen);
			if (module && name != module->names[channel]) {
				Console* const m = module;
				const int c = channel;
				change(m, [=]() {
					m->names[c] = name;
					m->nameChanged(c);
				}, "rename mixer channel");
			}
		}
		void onSelectKey(const SelectKeyEvent& e) override {
			if (e.action == GLFW_PRESS && (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER)) {
				apply();
				if (ui::MenuOverlay* const o = getAncestorOfType<ui::MenuOverlay>())
					o->requestDelete();
				e.consume(this);
				return;
			}
			ui::TextField::onSelectKey(e);
		}
		/** A click elsewhere keeps the name too (Esc closes the menu without it) */
		void onDeselect(const DeselectEvent& e) override {
			ui::TextField::onDeselect(e);
			apply();
		}
	};

	void channelMenu() {
		if (!module)
			return;
		Console* const m = module;
		const int c = channel;
		ui::Menu* const menu = createMenu();
		menu->addChild(createMenuLabel(string::f("Channel %d: name", c + 1)));
		NameEntry* const field = new NameEntry;
		field->module = m;
		field->channel = c;
		field->box.size.x = 150.f;
		field->placeholder = string::f("CH %d", c + 1);
		field->setText(m->names[c]);
		field->selectAll();
		menu->addChild(field);
		APP->event->setSelectedWidget(field);
		menu->addChild(new ui::MenuSeparator);
		menu->addChild(createMenuLabel("Colour"));
		for (int k = 0; k < kNumChannelColours; ++k)
			menu->addChild(createCheckMenuItem(kChannelColours[k].name, "", [=]() { return m->colours[c] == k; }, [=]() {
				if (m->colours[c] != k)
					change(m, [=]() { m->colours[c] = k; }, "colour mixer channel");
			}));
		menu->addChild(new ui::MenuSeparator);
		menu->addChild(createMenuItem("Reset name and colour", "", [=]() {
			change(m, [=]() {
				m->names[c].clear();
				m->colours[c] = 0;
				m->nameChanged(c);
			}, "reset mixer channel");
		}, m->names[c].empty() && m->colours[c] == 0));
	}
};

/** Background and legends of the master section. */
struct MasterSection : widget::Widget {
	uint32_t seed = 1;
	std::vector<std::pair<math::Vec, float>> knobs;

	void draw(const DrawArgs& args) override {
		NVGcontext* const vg = args.vg;
		const float w = box.size.x;
		nvgBeginPath(vg);
		nvgRect(vg, 0, 0, w, box.size.y);
		nvgFillColor(vg, st::panelDark());
		nvgFill(vg);
		st::patina(vg, box.size, seed, false);  // mixer view strips have no screws
		nvgBeginPath(vg);
		nvgMoveTo(vg, 0.5f, 0);
		nvgLineTo(vg, 0.5f, box.size.y);
		nvgStrokeWidth(vg, 1.f);
		nvgStrokeColor(vg, nvgRGB(0x0c, 0x0c, 0x0e));
		nvgStroke(vg);
		st::text(vg, math::Vec(w / 2, 15.f), "MASTER", 15.f, st::legend(), st::FONT_TITLE, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.8f);
		nvgBeginPath(vg);
		nvgRect(vg, 10.f, 28.f, w - 20.f, 2.5f);
		nvgFillColor(vg, kConsoleColor);
		nvgFill(vg);
		const struct { float x, y; const char* text; } labels[] = {
		    {55.f, 150.f, "METER"}, {55.f, 228.f, "RET A"}, {125.f, 228.f, "RET B"}, {55.f, 300.f, "SEND A"},
		    {125.f, 300.f, "SEND B"}, {55.f, 318.f, "PRE"}, {125.f, 318.f, "PRE"}, {55.f, 362.f, "POST"}, {125.f, 362.f, "POST"},
		    {236.f, 212.f, "MASTER"}, {90.f, 444.f, "CLIP"}, {78.f, 470.f, "L"}, {102.f, 470.f, "R"},
		};
		for (const auto& l : labels)
			st::text(vg, math::Vec(l.x, l.y), l.text, 8.f, st::legend(), st::FONT_LABEL, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.6f);
		sectionLine(vg, 12.f, 170.f, 136.f, "SOURCE");
		sectionLine(vg, 12.f, 170.f, 212.f, "RETURNS");
		sectionLine(vg, 12.f, 170.f, 286.f, "SENDS");
		sectionLine(vg, 12.f, 170.f, 386.f, "OUTPUT");
		for (const std::pair<math::Vec, float>& k : knobs)
			knobScale(vg, k.first, k.second);
		st::text(vg, math::Vec(90.f, 600.f), "TAB / ESC: RACK", 7.5f, st::legendDim(), st::FONT_LABEL, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 1.f);
		Widget::draw(args);
	}
};

struct ConsoleView : widget::Widget {
	Console* module;
	ui::ScrollWidget* scroll;
	widget::ZoomWidget* stripZoom;
	widget::ZoomWidget* masterZoom;

	explicit ConsoleView(Console* m) : module(m) {
		scroll = new ui::ScrollWidget;
		addChild(scroll);
		stripZoom = new widget::ZoomWidget;
		scroll->container->addChild(stripZoom);
		for (int i = 0; i < module->n; ++i)
			stripZoom->addChild(createStrip(i));
		masterZoom = new widget::ZoomWidget;
		masterZoom->addChild(createMaster());
		addChild(masterZoom);
	}

	Strip* createStrip(int i) {
		Strip* const s = new Strip;
		s->module = module;
		s->channel = i;
		s->seed = (uint32_t) module->id * 2654435761u + (uint32_t) i * 40503u + 7u;
		s->box = math::Rect(i * kStripW, 0, kStripW, kDesignH);
		const float cx = kStripW / 2;
		auto knobAt = [&](int param, float x, float y, float mm, NVGcolor cap) {
			st::Knob* const k = makeKnob(module, param, math::Vec(x, y), mm, cap);
			s->knobs.push_back(std::make_pair(math::Vec(x, y), k->box.size.x / 2));
			s->addChild(k);
		};
		auto knob = [&](int param, float y, float mm, NVGcolor cap) { knobAt(param, cx, y, mm, cap); };
		knob(module->ch(i, CH_HIGH), 68.f, 8.f, kCapWhite);
		knob(module->ch(i, CH_MID), 110.f, 8.f, kCapWhite);
		knobAt(module->ch(i, CH_FREQ), cx - kEqPairDx, 151.f, 6.5f, kCapGrey);
		knobAt(module->qParam(i), cx + kEqPairDx, 151.f, 6.5f, kCapGrey);
		knob(module->ch(i, CH_LOW), 194.f, 8.f, kCapWhite);
		knob(module->ch(i, CH_SEND_A), 254.f, 8.f, kCapWhite);
		knob(module->ch(i, CH_SEND_B), 296.f, 8.f, kCapWhite);
		knob(module->ch(i, CH_PAN), 356.f, 7.f, kCapGrey);
		s->addChild(makeButton(module, module->ch(i, CH_MUTE), module->muteLight(i), math::Vec(cx - 15.f, 386.f), math::Vec(26.f, 18.f),
		                       kMuteRed, "M"));
		s->addChild(makeButton(module, module->ch(i, CH_SOLO), module->soloLight(i), math::Vec(cx + 15.f, 386.f), math::Vec(26.f, 18.f),
		                       kSoloOrange, "S"));
		Fader* const f = createParam<Fader>(math::Vec(4.f, 412.f), module, module->ch(i, CH_FADER));
		f->box.size = math::Vec(48.f, 214.f);
		s->addChild(f);
		LedMeter* const led = new LedMeter;
		led->module = module;
		led->channel = i;
		led->box = math::Rect(53.f, 418.f, 6.f, 202.f);  // the dBFS scale fits right of it
		s->addChild(led);
		s->addChild(makeClipLed(&module->clip[i], math::Vec(56.f, 411.f), 7.f));
		return s;
	}

	MasterSection* createMaster() {
		MasterSection* const s = new MasterSection;
		s->seed = (uint32_t) module->id * 2246822519u + 99u;
		s->box = math::Rect(0, 0, kMasterW, kDesignH);
		for (int r = 0; r < 2; ++r) {
			VuMeter* const vu = new VuMeter;
			vu->module = module;
			vu->right = r == 1;
			vu->box = math::Rect(12.f + r * 142.f, 40.f, 134.f, 88.f);
			s->addChild(vu);
		}
		s->addChild(makeKnob(module, module->global(G_METER), math::Vec(55.f, 175.f), 9.f, kCapBlack));
		SourceReadout* const ro = new SourceReadout;
		ro->module = module;
		ro->fontSize = 11.f;
		ro->box = math::Rect(92.f, 163.f, 78.f, 24.f);
		s->addChild(ro);
		for (int r = 0; r < 2; ++r) {
			st::Knob* const k = makeKnob(module, module->global(r == 0 ? G_RETURN_A : G_RETURN_B), math::Vec(55.f + r * 70.f, 254.f), 9.f, kCapWhite);
			s->knobs.push_back(std::make_pair(math::Vec(55.f + r * 70.f, 254.f), k->box.size.x / 2));
			s->addChild(k);
		}
		for (int r = 0; r < 2; ++r) {
			st::Toggle* const t = createParam<st::Toggle>(math::Vec(), module, module->global(r == 0 ? G_SEND_A_PRE : G_SEND_B_PRE));
			t->box.pos = math::Vec(55.f + r * 70.f, 340.f).minus(t->box.size.div(2));
			s->addChild(t);
		}
		s->addChild(makeButton(module, module->global(G_MASTER_MUTE), module->masterMuteLight(), math::Vec(90.f, 420.f), math::Vec(44.f, 22.f),
		                       kMuteRed, "MUTE"));
		s->addChild(makeClipLed(&module->clipL, math::Vec(78.f, 456.f), 9.f));
		s->addChild(makeClipLed(&module->clipR, math::Vec(102.f, 456.f), 9.f));
		Fader* const f = createParam<Fader>(math::Vec(196.f, 226.f), module, module->global(G_MASTER));
		f->box.size = math::Vec(64.f, 390.f);
		f->capHeight = 22.f;
		f->capColor = nvgRGB(0xc8, 0x44, 0x3a);  // the master fader has a red cap, as on hardware
		s->addChild(f);
		return s;
	}

	void step() override {
		const float zoom = math::clamp((box.size.y - 16.f) / kDesignH, 0.55f, 1.6f);
		const float masterW = kMasterW * zoom;
		masterZoom->setZoom(zoom);
		masterZoom->box = math::Rect(box.size.x - masterW, 0, masterW, kDesignH * zoom);
		stripZoom->setZoom(zoom);
		stripZoom->box = math::Rect(0, 0, module->n * kStripW * zoom, kDesignH * zoom);
		scroll->box = math::Rect(0, 0, std::max(0.f, box.size.x - masterW), box.size.y);
		Widget::step();
	}
};


// ---------------------------------------------------------------------------------------------------------
// Module widget

struct InactiveNotice : widget::TransparentWidget {
	Console* module = nullptr;
	void draw(const DrawArgs& args) override {
		if (!module || module->owner().load() == module || module->owner().load() == nullptr)
			return;
		NVGcontext* const vg = args.vg;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, box.size.x, box.size.y, 3.f);
		nvgFillColor(vg, nvgRGBA(0xc8, 0x30, 0x28, 0xe0));
		nvgFill(vg);
		st::text(vg, box.size.div(2), "SECOND CONSOLE - INACTIVE", 8.f, color::WHITE, st::FONT_LABEL, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.6f);
	}
};

struct ConsoleWidget : JXMPModuleWidget, patchcore::MixerProvider {
	Console* console;

	ConsoleWidget(Console* const module, int channels) : console(module) {
		setup(module, "JX-CONSOLE", kConsoleColor, 18);
		styled();
		const float w = 91.44f;

		// METERS: the two VU meters
		section(4.f, 20.5f, w - 8.f, 30.f, string::f("METERS · %d CH", channels).c_str());
		for (int r = 0; r < 2; ++r) {
			VuMeter* const vu = new VuMeter;
			vu->module = module;
			vu->right = r == 1;
			vu->box = math::Rect(mm2px(math::Vec(6.f + r * 40.7f, 25.f)), mm2px(math::Vec(38.7f, 25.f)));
			addChild(vu);
		}

		// SOURCE: what the meters show
		section(4.f, 56.f, w - 8.f, 20.f, "SOURCE");
		label(math::Vec(16.f, 61.f), "METER", 7.f);
		knob(math::Vec(16.f, 70.5f), module ? module->global(G_METER) : 7 * CH_PARAMS + G_METER, 9.f, st::CAP_BLACK, 0.f, (float) channels,
		     {});
		SourceReadout* const ro = new SourceReadout;
		ro->module = module;
		ro->box = math::Rect(mm2px(math::Vec(28.f, 66.5f)), mm2px(math::Vec(24.f, 8.f)));
		addChild(ro);
		label(math::Vec(70.f, 66.f), "DOUBLE-CLICK", 6.f);
		label(math::Vec(70.f, 71.f), "OPENS THE MIXER", 6.f);

		// MASTER: mute and fader
		section(4.f, 82.f, w - 8.f, 36.f, "MASTER");
		addParam(makeButton(module, module ? module->global(G_MASTER_MUTE) : 0, module ? module->masterMuteLight() : 0,
		                    mm2px(math::Vec(16.f, 96.f)), mm2px(math::Vec(11.f, 7.f)), kMuteRed, "MUTE"));
		// CLIP L / R: the master reached 0 dBFS (a click clears it)
		label(math::Vec(16.f, 104.f), "CLIP", 6.f);
		label(math::Vec(11.5f, 113.5f), "L", 6.f);
		label(math::Vec(20.5f, 113.5f), "R", 6.f);
		if (module) {
			addChild(makeClipLed(&module->clipL, mm2px(math::Vec(11.5f, 108.5f)), mm2px(2.6f)));
			addChild(makeClipLed(&module->clipR, mm2px(math::Vec(20.5f, 108.5f)), mm2px(2.6f)));
		}
		Fader* const f = createParam<Fader>(mm2px(math::Vec(48.f, 84.5f)), module, module ? module->global(G_MASTER) : 0);
		f->box.size = mm2px(math::Vec(30.f, 33.5f));
		f->capHeight = mm2px(5.f);
		addParam(f);

		InactiveNotice* const notice = new InactiveNotice;
		notice->module = module;
		notice->box = math::Rect(mm2px(math::Vec(6.f, 34.f)), mm2px(math::Vec(w - 12.f, 7.f)));
		addChild(notice);

		// Back: channel inputs in rows of eight, then returns, sends and the main outputs
		for (int i = 0; i < channels; ++i)
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(9.5f + (i % 8) * 10.35f, 30.f + (i / 8) * 15.f)), module, i));
		for (int j = 0; j < 4; ++j)
			addInput(createInputCentered<PJ301MPort>(mm2px(math::Vec(9.5f + j * 10.35f, 98.f)), module, channels + j));
		for (int j = 0; j < 4; ++j)
			addOutput(createOutputCentered<PJ301MPort>(mm2px(math::Vec(9.5f + (4 + j) * 10.35f, 98.f)), module, j));
	}

	widget::Widget* createMixerView() override {
		return new ConsoleView(console);
	}

	bool mixerActive() override {
		if (!console)
			return false;
		Console* const o = console->owner().load();
		return o == console || o == nullptr;
	}

	void appendContextMenu(ui::Menu* menu) override {
		JXMPModuleWidget::appendContextMenu(menu);
		if (!console)
			return;
		Console* const m = console;
		menu->addChild(new ui::MenuSeparator);
		const std::vector<std::pair<float, std::string>> refs = {
		    {cs::kVuRefRack, "0 VU = -9 dBFS (a 5 V sine, Rack level)"},
		    {cs::kVuRefHot, "0 VU = -14 dBFS"},
		    {cs::kVuRefStudio, "0 VU = -18 dBFS (studio, EBU R68)"},
		};
		menu->addChild(createSubmenuItem("VU meter reference", string::f("%.0f dBFS", m->vuRef()), [=](ui::Menu* sub) {
			for (const auto& r : refs) {
				const float ref = r.first;
				sub->addChild(createCheckMenuItem(r.second, "", [=]() { return std::fabs(m->vuRef() - ref) < 0.01f; },
				                                  [=]() { m->setVuRef(ref); }));
			}
		}));
	}

	void onDoubleClick(const DoubleClickEvent& e) override {
		if (mixerActive()) {
			patchcore::showMixer(true);
			e.consume(this);
		}
	}
};

template <int N>
struct ConsoleWidgetN : ConsoleWidget {
	ConsoleWidgetN(ConsoleN<N>* module) : ConsoleWidget(module, N) {}
};

} // namespace


Model* modelJXMPConsole4 = createModel<ConsoleN<4>, ConsoleWidgetN<4>>("Console4");
Model* modelJXMPConsole8 = createModel<ConsoleN<8>, ConsoleWidgetN<8>>("Console8");
Model* modelJXMPConsole16 = createModel<ConsoleN<16>, ConsoleWidgetN<16>>("Console16");
Model* modelJXMPConsole32 = createModel<ConsoleN<32>, ConsoleWidgetN<32>>("Console32");

// Only one console per project
static const bool consoleSingletons = [] {
	for (Model* const m : {modelJXMPConsole4, modelJXMPConsole8, modelJXMPConsole16, modelJXMPConsole32})
		patchcore::registerSingletonModel(m, "jxmp-console");
	return true;
}();
