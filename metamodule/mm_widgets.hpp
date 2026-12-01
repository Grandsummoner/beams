#pragma once
// MetaModule-only widget substitutes for Beams.
//
// Only included when building with -DMETAMODULE (see CMakeLists.txt in this
// folder). The VCV Rack build never sees this file.
//
// MetaModule draws Param/Jack/Light widgets itself (no NanoVG), so Beams'
// hand-drawn widgets can't render there. Each class below keeps the SAME NAME
// and the SAME public fields the construction code in Beams.cpp already sets,
// but uses the pattern proven on hardware by skyline-mm and the other family
// ports: artwork bundled with the plugin and loaded with asset::plugin()
// (svg/*.svg, pre-rendered 1:1 to assets/*.png), on stock SvgPort / SvgSwitch /
// SvgKnob bases.
//
//  - Jacks: bundled SVG jack.
//  - Knobs: bundled 6 mm knob SVG, ring colour brass / maroon / dark picked
//    from the ringColor the widget code sets.
//  - SMPL / FILL / INV / MUTE: latching switches with bundled on/off frames
//    (labels are part of the frame art).
//  - LOAD: momentary switch. Beams.cpp watches its LOAD_PARAM and opens the
//    firmware's async folder browser (see process()); there's no desktop file
//    dialog on the device.
//  - Round-robin dots: lights (Beams::RR_DOT_LIGHT), added in BeamsWidget.
#include "plugin.hpp"
#include "BeamsLayout.hpp"

using namespace rack::componentlibrary;

inline std::shared_ptr<window::Svg> beamsSvg(const char* name) {
	return APP->window->loadSvg(asset::plugin(pluginInstance, std::string("res/") + name + ".svg"));
}

template <class T>
T* placeParam(Module* module, int paramId, float cxMm, float cyMm, float wMm, float hMm) {
	(void) wMm; (void) hMm;  // sizes come from the bundled artwork
	T* w = createParam<T>(Vec(), module, paramId);
	w->box.pos = mm2px(Vec(cxMm, cyMm)).minus(w->box.size.div(2.f));
	return w;
}

struct BeamsPort : app::SvgPort {
	BeamsPort() {
		setSvg(beamsSvg("BeamsJack"));
	}
};
#define PJ301MPort BeamsPort

struct BeamsKnob : app::SvgKnob {
	NVGcolor ringColor = nvgRGB(0x4A, 0x44, 0x38);  // read in addParam() below to pick the art
	BeamsKnob() {
		minAngle = -0.83f * (float) M_PI;
		maxAngle = 0.83f * (float) M_PI;
		setSvg(beamsSvg("BeamsKnob"));
	}
};

struct SwitchWithFrames : app::SvgSwitch {
	void setFrames(const char* off, const char* on) {
		addFrame(beamsSvg(off));
		addFrame(beamsSvg(on));
	}
};

struct RRModeButton : SwitchWithFrames {  // SMPL: off = sequential, on = random
	RRModeButton() { setFrames("BeamsSmplOff", "BeamsSmplOn"); }
};

struct FillToggleButton : SwitchWithFrames {  // base for FILL / INV / MUTE
	const char* label = "";   // ignored on MetaModule (art is chosen by param id)
	NVGcolor onColor{};       // ignored on MetaModule
};
struct FillSwitch : FillToggleButton { FillSwitch() { setFrames("BeamsFillOff", "BeamsFillOn"); } };
struct InvSwitch : FillToggleButton { InvSwitch() { setFrames("BeamsInvOff", "BeamsInvOn"); } };
struct MuteSwitch : FillToggleButton { MuteSwitch() { setFrames("BeamsMuteOff", "BeamsMuteOn"); } };

// The widget code asks for FillToggleButton for all three; pick the right
// art by which param it is for.
template <>
inline FillToggleButton* placeParam<FillToggleButton>(Module* module, int paramId, float cxMm, float cyMm, float, float) {
	FillToggleButton* b;
	if (paramId >= Beams::MUTE_PARAM && paramId < Beams::MUTE_PARAM + 4) b = new MuteSwitch;
	else if (paramId >= Beams::INV_PARAM && paramId < Beams::INV_PARAM + 4) b = new InvSwitch;
	else b = new FillSwitch;
	b->module = module;
	b->paramId = paramId;
	b->initParamQuantity();
	b->box.pos = mm2px(Vec(cxMm, cyMm)).minus(b->box.size.div(2.f));
	return b;
}

struct LoadButton : SwitchWithFrames {  // momentary
	LoadButton() {
		momentary = true;
		setFrames("BeamsLoadOff", "BeamsLoadOn");
	}
};

// Pulled into BeamsWidget (see Beams.cpp): pick each knob's ring-colour art.
#define MM_WIDGET_ADDPARAM_OVERLOADS \
	using ModuleWidget::addParam; \
	void addParam(BeamsKnob* k) { \
		if (k->ringColor.g < 0.2f) k->setSvg(beamsSvg("BeamsKnobMaroon")); \
		else if (k->ringColor.g < 0.5f && k->ringColor.r > 0.4f) k->setSvg(beamsSvg("BeamsKnobBrass")); \
		ModuleWidget::addParam(static_cast<app::ParamWidget*>(k)); \
	}
