// Front panel layout of Tides 2 (positions in mm from the panel's top-left, taken from
// the upstream panel drawing, third_party/eurorack/tides2/hardware_design/panel).
#include "tides2_module.h"

namespace lambda {

const PanelLayout* Tides2Module::panelLayout() const {
  static const PanelLayout layout = [] {
    PanelLayout p;
    p.widthMm = 70.8f;

    // Mode buttons with their lamps: range, output mode, ramp mode.
    p.button("range", 7.43f, 16.15f, 5.2f, true).lamp(13.78f, 16.15f, 3.1f, "range");
    p.button("output_mode", 63.32f, 16.15f, 5.2f, true).lamp(56.97f, 16.15f, 3.1f, "output_mode");
    p.button("ramp_mode", 35.38f, 38.7f, 5.2f, true).lamp(35.37f, 33.45f, 3.1f, "ramp_mode");

    p.knob("frequency", 16.32f, 33.45f, 7.5f).knob("shape", 54.42f, 33.45f, 7.5f);
    p.knob("smoothness", 35.38f, 55.55f, 7.5f);
    p.knob("slope", 11.58f, 60.6f, 7.5f).knob("shift", 59.17f, 60.6f, 7.5f);
    p.label("FREQUENCY", 16.4f, 46.0f).label("SHAPE", 54.4f, 46.0f).label("SMOOTHNESS", 35.4f, 66.0f);
    p.label("SLOPE", 11.6f, 71.0f).label("SHIFT/LEVEL", 59.2f, 71.0f);

    // Attenuverters (no parameter: the host does the modulating).
    const float ax[5] = {9.28f, 22.32f, 35.37f, 48.42f, 61.47f};
    for (float x : ax) p.knob("", x, 80.6f, 6.8f);

    // Sockets: six CV inputs, then trigger, clock and the four outputs.
    const float jx[6] = {6.78f, 18.22f, 29.68f, 41.12f, 52.57f, 64.02f};
    const char* cv[6] = {"SLOPE", "FREQ", "V/OCT", "SMOOTH", "SHAPE", "SHIFT"};
    for (int i = 0; i < 6; ++i) p.jack(cv[i], jx[i], 96.5f, 6.5f);
    p.jack("TRIG", jx[0], 111.1f, 6.5f).jack("CLOCK", jx[1], 111.1f, 6.5f);
    p.label("TRIG", jx[0], 104.8f).label("CLOCK", jx[1], 104.8f);
    const char* out[4] = {"1", "2", "3", "4"};
    for (int i = 0; i < 4; ++i) {
      p.jack(out[i], jx[2 + i], 111.1f, 6.5f, true).lamp(jx[2 + i] - 3.5f, 104.75f, 3.1f);
      p.label(out[i], jx[2 + i] + 0.5f, 104.8f);
    }
    return p;
  }();
  return &layout;
}

}  // namespace lambda
