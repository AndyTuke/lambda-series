// Front panel layout of Plaits (positions in mm from the panel's top-left, taken from
// the upstream panel drawing, third_party/eurorack/plaits/hardware_design/panel).
#include "plaits_module.h"

namespace lambda {

const PanelLayout* PlaitsModule::panelLayout() const {
  static const PanelLayout layout = [] {
    PanelLayout p;
    p.widthMm = 60.6f;

    // Frequency and Harmonics, Timbre and Morph.
    p.knob("transpose", 12.23f, 29.19f, 7.5f).knob("harmonics", 48.41f, 29.19f, 7.5f);
    p.knob("timbre", 10.97f, 56.49f, 7.5f).knob("morph", 49.65f, 56.49f, 7.5f);
    p.label("FREQUENCY", 12.3f, 42.2f).label("HARMONICS", 48.4f, 42.2f);
    p.label("TIMBRE", 10.6f, 67.5f).label("MORPH", 49.5f, 67.5f).label("FM", 30.2f, 72.9f);

    // Model: previous and next buttons, and the 16 model lamps in two banks.
    p.stepButton("engine", -1, "<", 25.86f, 17.09f, 5.2f).stepButton("engine", 1, ">", 34.76f, 17.09f, 5.2f);
    for (int i = 0; i < 8; ++i) {
      const float y = 24.74f + 5.4f * static_cast<float>(i);
      p.choiceButton("engine", i, 25.9f, y, 3.2f).choiceButton("engine", i + 8, 34.7f, y, 3.2f);
    }

    // Attenuverters for the three CV inputs.
    p.knob("timbre_amount", 10.97f, 80.59f, 6.8f).knob("fm_amount", 30.30f, 80.59f, 6.8f)
        .knob("morph_amount", 49.64f, 80.59f, 6.8f);

    // Sockets.
    const float x[5] = {7.42f, 18.87f, 30.31f, 41.76f, 53.21f};
    const char* cv[5] = {"MODEL", "TIMBRE", "FM", "MORPH", "HARMO"};
    const char* io[5] = {"TRIG", "LEVEL", "V/OCT", "OUT", "AUX"};
    for (int i = 0; i < 5; ++i) {
      p.jack(cv[i], x[i], 96.49f, 6.5f).jack(io[i], x[i], 111.09f, 6.5f, i >= 3);
    }
    p.label("MODEL", 7.4f, 90.0f).label("HARMO", 53.2f, 90.0f);
    for (int i = 0; i < 5; ++i) p.label(io[i], x[i], 104.8f);
    return p;
  }();
  return &layout;
}

}  // namespace lambda
