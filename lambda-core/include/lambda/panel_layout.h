// λ-series core: where each control sits on a module's front panel.
//
// A module may describe its panel so the plugin editor can put every control in the
// same place as on the hardware. Positions are in millimetres from the panel's top-left
// corner, taken from the upstream panel drawings (hardware_design/panel). The editor
// draws a plain placeholder panel for now; a background image can be added behind the
// same layout later. JUCE-free: the editor lives in lambda-shell.
#pragma once

#include <string>
#include <vector>

namespace lambda {

enum class PanelItemKind {
  Knob,    // rotary pot bound to a continuous parameter (no parameter: an inert pot)
  Slider,  // vertical slider bound to a continuous parameter
  Button,  // push button that steps a Choice or Toggle parameter, with a lamp
  Switch,  // 3-position toggle that steps a Choice parameter
  Jack,    // decoration: an input or output socket (label only)
  Lamp,    // an indicator light; with a parameter it shows that parameter's current choice
  Text     // decoration: a printed label
};

struct PanelItem {
  PanelItemKind kind = PanelItemKind::Text;
  std::string param;  // parameter id (Knob, Slider, Button, Switch); empty otherwise
  std::string text;   // printed label (Text, Jack) or caption
  float x = 0.0f;     // centre, mm from the panel's left edge
  float y = 0.0f;     // centre, mm from the panel's top edge
  float w = 0.0f;     // diameter (round items) or width (Slider), mm
  float h = 0.0f;     // height (Slider), mm
  bool output = false;  // Jack: an output rather than an input
  bool showValue = false;  // Button: print the current choice under the control
  int choice = -1;    // Button: set the parameter to this value (a direct-select button)
  int step = 0;       // Button: add this to the value, wrapping (previous / next button)
};

struct PanelLayout {
  float widthMm = 0.0f;
  float heightMm = 128.5f;  // 3U Eurorack
  std::vector<PanelItem> items;

  PanelLayout& knob(const char* param, float x, float y, float d) {
    PanelItem i; i.kind = PanelItemKind::Knob; i.param = param; i.x = x; i.y = y; i.w = d;
    items.push_back(i); return *this;
  }
  PanelLayout& slider(const char* param, float x, float y, float w, float h) {
    PanelItem i; i.kind = PanelItemKind::Slider; i.param = param; i.x = x; i.y = y; i.w = w; i.h = h;
    items.push_back(i); return *this;
  }
  PanelLayout& button(const char* param, float x, float y, float d, bool showValue = false) {
    PanelItem i; i.kind = PanelItemKind::Button; i.param = param; i.x = x; i.y = y; i.w = d;
    i.showValue = showValue; items.push_back(i); return *this;
  }
  PanelLayout& choiceButton(const char* param, int choice, float x, float y, float d) {
    PanelItem i; i.kind = PanelItemKind::Button; i.param = param; i.x = x; i.y = y; i.w = d;
    i.choice = choice; items.push_back(i); return *this;
  }
  PanelLayout& stepButton(const char* param, int step, const char* text, float x, float y, float d) {
    PanelItem i; i.kind = PanelItemKind::Button; i.param = param; i.text = text; i.x = x; i.y = y;
    i.w = d; i.step = step; items.push_back(i); return *this;
  }
  PanelLayout& toggleSwitch(const char* param, float x, float y, float d) {
    PanelItem i; i.kind = PanelItemKind::Switch; i.param = param; i.x = x; i.y = y; i.w = d;
    items.push_back(i); return *this;
  }
  PanelLayout& jack(const char* text, float x, float y, float d, bool output = false) {
    PanelItem i; i.kind = PanelItemKind::Jack; i.text = text; i.x = x; i.y = y; i.w = d;
    i.output = output; items.push_back(i); return *this;
  }
  PanelLayout& lamp(float x, float y, float d, const char* param = "") {
    PanelItem i; i.kind = PanelItemKind::Lamp; i.param = param; i.x = x; i.y = y; i.w = d;
    items.push_back(i); return *this;
  }
  PanelLayout& label(const char* text, float x, float y) {
    PanelItem i; i.kind = PanelItemKind::Text; i.text = text; i.x = x; i.y = y;
    items.push_back(i); return *this;
  }
};

}  // namespace lambda
