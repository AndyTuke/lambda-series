// Front panel layout of Marbles (positions in mm from the panel's top-left, taken from
// the upstream panel drawing, third_party/eurorack/marbles/hardware_design/panel).
#include "marbles_module.h"

namespace lambda {

const PanelLayout* MarblesModule::panelLayout() const {
  static const PanelLayout layout = [] {
    PanelLayout p;
    p.widthMm = 91.3f;

    // The two Deja vu switches (t and X) and the Deja vu and Length knobs.
    p.toggleSwitch("t_deja_vu", 16.5f, 17.75f, 5.0f).toggleSwitch("x_deja_vu", 74.8f, 17.75f, 5.0f);
    p.label("t", 6.0f, 17.8f).label("X", 85.0f, 17.8f);
    p.knob("deja_vu", 45.65f, 22.2f, 7.5f).label("DEJA VU", 45.7f, 33.2f);
    p.knob("length", 45.65f, 51.1f, 7.5f).label("LENGTH", 45.7f, 62.3f);

    // t section: model button, range button, Rate, Bias, Jitter.
    p.button("t_model", 6.9f, 38.75f, 5.2f, true).lamp(6.9f, 29.85f, 3.1f, "t_model");
    p.button("t_range", 26.6f, 59.65f, 5.2f, true).lamp(26.6f, 53.95f, 3.1f, "t_range");
    p.knob("rate", 23.4f, 35.2f, 7.5f).label("RATE", 23.4f, 48.3f);
    p.knob("t_bias", 9.5f, 58.35f, 7.5f).label("BIAS", 9.5f, 69.5f);
    p.knob("jitter", 31.5f, 73.65f, 7.5f).label("JITTER", 31.5f, 84.7f);

    // X section: control mode button, range button, Spread, Bias, Steps.
    p.button("x_control", 84.4f, 38.75f, 5.2f, true).lamp(84.4f, 29.85f, 3.1f, "x_control");
    p.button("x_range", 64.7f, 59.65f, 5.2f, true).lamp(64.7f, 53.95f, 3.1f, "x_range");
    p.knob("x_spread", 67.9f, 35.2f, 7.5f).label("SPREAD", 67.9f, 48.3f);
    p.knob("x_bias", 81.8f, 58.35f, 7.5f).label("BIAS", 81.8f, 69.5f);
    p.knob("x_steps", 59.8f, 73.65f, 7.5f).label("STEPS", 59.8f, 84.7f);

    // Sockets: Bias CVs, the seven inputs and the seven outputs.
    p.jack("BIAS CV", 9.5f, 81.9f, 6.5f).jack("BIAS CV", 81.8f, 81.9f, 6.5f);
    const char* in[7] = {"CLOCK", "RATE", "JITTER", "DEJA VU", "STEPS", "SPREAD", "CLOCK"};
    const char* out[7] = {"t1", "t2", "t3", "Y", "X1", "X2", "X3"};
    for (int i = 0; i < 7; ++i) {
      const float x = 9.5f + 12.05f * static_cast<float>(i);
      p.jack(in[i], x, 96.5f, 6.5f).jack(out[i], x, 111.1f, 6.5f, true);
      p.lamp(x - 3.5f, 104.75f, 3.1f).label(out[i], x + 0.5f, 104.75f);
    }
    p.label("CLOCK", 9.5f, 90.0f).label("DEJA VU", 45.65f, 90.0f).label("CLOCK", 81.8f, 90.0f);
    return p;
  }();
  return &layout;
}

}  // namespace lambda
