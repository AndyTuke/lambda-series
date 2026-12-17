// Front panel layout of Stages (positions in mm from the panel's top-left, taken from
// the upstream panel drawing, third_party/eurorack/stages/hardware_design/panel).
#include <string>

#include "stages_module.h"

namespace lambda {

const PanelLayout* StagesModule::panelLayout() const {
  static const PanelLayout layout = [] {
    PanelLayout p;
    p.widthMm = 70.8f;
    static std::string ids[kNumChannels][kParamsPerChannel];  // ids must outlive the layout
    const char* names[kParamsPerChannel] = {"type", "loop", "gate", "level", "shape"};
    p.label("SHAPE / TIME", 35.4f, 23.0f).label("TIME / LEVEL", 35.4f, 75.5f).label("GATE", 35.4f, 89.0f);
    for (int c = 0; c < kNumChannels; ++c) {
      const float x = 6.84f + 11.444f * static_cast<float>(c);
      for (int k = 0; k < kParamsPerChannel; ++k) {
        ids[c][k] = "ch" + std::to_string(c + 1) + "_" + names[k];
      }
      p.knob(ids[c][kShape].c_str(), x, 17.09f, 6.8f);                       // shape / time pot
      p.lamp(x, 28.29f, 3.1f, ids[c][kType].c_str());                        // segment type lamp
      p.button(ids[c][kLoop].c_str(), x + 4.2f, 28.29f, 3.1f);               // loop on / off
      p.button(ids[c][kType].c_str(), x, 35.04f, 5.2f, true);                // segment type button
      p.slider(ids[c][kLevel].c_str(), x, 56.52f, 3.2f, 27.4f);              // time / level slider
      p.jack("CV", x, 81.89f, 6.4f);                                         // time / level CV
      p.button(ids[c][kGate].c_str(), x, 96.49f, 6.4f, true);                // gate source (the jack)
      p.jack(std::to_string(c + 1).c_str(), x, 111.09f, 6.4f, true);         // output
      p.lamp(x - 3.0f, 104.74f, 3.1f);
      p.label(std::to_string(c + 1).c_str(), x + 0.5f, 104.8f);
    }
    return p;
  }();
  return &layout;
}

}  // namespace lambda
