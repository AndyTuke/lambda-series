#include "PanelEditor.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace lambda {

namespace {

const juce::Colour kPanel{0xff24272c};
const juce::Colour kPanelEdge{0xff3a3e45};
const juce::Colour kInk{0xffd9dce1};
const juce::Colour kDim{0xff7d828b};
const juce::Colour kHole{0xff14161a};
const juce::Colour kMetal{0xffb9bdc4};
// Lamp colours: the hardware uses teal, orange and pink for the first three choices.
const juce::Colour kLamps[] = {juce::Colour{0xff22b6b0}, juce::Colour{0xfff0a020}, juce::Colour{0xffe0405e},
                               juce::Colour{0xff7a8fe0}, juce::Colour{0xff9ccf4a}, juce::Colour{0xffd0d0d0}};

juce::Colour lampColour(int index) { return kLamps[std::clamp(index, 0, 5)]; }

}  // namespace

// Draws knobs and sliders the same way for every module.
class PanelEditor::Look : public juce::LookAndFeel_V4 {
 public:
  void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float startAngle,
                        float endAngle, juce::Slider& s) override {
    const auto b = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                          static_cast<float>(w), static_cast<float>(h)).reduced(1.0f);
    const float r = std::min(b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const bool live = s.isEnabled();
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.fillEllipse(c.x - r + 1.5f, c.y - r + 2.0f, r * 2, r * 2);
    g.setGradientFill(juce::ColourGradient(live ? juce::Colour{0xffd5d8de} : juce::Colour{0xff5c6068},
                                           c.x - r * 0.4f, c.y - r * 0.5f,
                                           live ? juce::Colour{0xff7e838c} : juce::Colour{0xff3c4046},
                                           c.x + r * 0.6f, c.y + r, true));
    g.fillEllipse(c.x - r, c.y - r, r * 2, r * 2);
    g.setColour(juce::Colours::black.withAlpha(0.5f));
    g.drawEllipse(c.x - r, c.y - r, r * 2, r * 2, 1.0f);
    const float a = startAngle + pos * (endAngle - startAngle);
    juce::Path p;
    p.addRoundedRectangle(-1.4f, -r + 2.0f, 2.8f, r * 0.55f, 1.2f);
    g.setColour(live ? juce::Colour{0xff16181c} : juce::Colour{0xff2c2f34});
    g.fillPath(p, juce::AffineTransform::rotation(a).translated(c.x, c.y));
  }

  void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float minPos,
                        float maxPos, juce::Slider::SliderStyle style, juce::Slider& s) override {
    if (style != juce::Slider::LinearVertical) {  // the plain strip below the panel
      juce::LookAndFeel_V4::drawLinearSlider(g, x, y, w, h, pos, minPos, maxPos, style, s);
      return;
    }
    const float cx = x + w * 0.5f;
    g.setColour(kHole);
    g.fillRoundedRectangle(cx - 2.2f, static_cast<float>(y), 4.4f, static_cast<float>(h), 2.2f);
    const float thumbH = 18.0f, thumbW = static_cast<float>(w);
    g.setGradientFill(juce::ColourGradient(juce::Colour{0xffe2e4e8}, cx, pos - thumbH * 0.5f,
                                           juce::Colour{0xff8a8f98}, cx, pos + thumbH * 0.5f, false));
    g.fillRoundedRectangle(cx - thumbW * 0.5f, pos - thumbH * 0.5f, thumbW, thumbH, 3.0f);
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    g.fillRect(cx - thumbW * 0.5f + 3.0f, pos - 0.75f, thumbW - 6.0f, 1.5f);
  }
};

// A push button or toggle switch for a Choice or Toggle parameter, with a lamp.
class PanelEditor::ParamButton : public juce::Component {
 public:
  ParamButton(juce::RangedAudioParameter& param, const PanelItem& item)
      : param_(param), item_(item), attachment_(param, [this](float v) {
          value_ = v;
          repaint();
        }) {
    attachment_.sendInitialUpdate();
  }

  void mouseDown(const juce::MouseEvent& e) override {
    const int count = static_cast<int>(std::lround(param_.getNormalisableRange().end -
                                                   param_.getNormalisableRange().start)) + 1;
    const int cur = static_cast<int>(std::lround(value_));
    int next = cur;
    if (item_.choice >= 0) next = item_.choice;
    else if (item_.step != 0) next = (cur + item_.step % count + count) % count;
    else if (item_.kind == PanelItemKind::Switch) next = e.y < getHeight() / 2 ? (cur + 1) % count : (cur + count - 1) % count;
    else next = (cur + 1) % count;
    attachment_.setValueAsCompleteGesture(static_cast<float>(next));
  }

  void paint(juce::Graphics& g) override {
    const auto b = getLocalBounds().toFloat();
    const int index = static_cast<int>(std::lround(value_));
    if (item_.kind == PanelItemKind::Switch) {
      // Three-position toggle: a capsule slot with a lever at the current position.
      const float count = param_.getNormalisableRange().end - param_.getNormalisableRange().start + 1.0f;
      const float t = count > 1 ? static_cast<float>(index) / (count - 1.0f) : 0.0f;
      const auto slot = b.withSizeKeepingCentre(b.getWidth() * 0.5f, b.getHeight() * 0.95f);
      g.setColour(kHole);
      g.fillRoundedRectangle(slot, slot.getWidth() * 0.5f);
      const float ly = slot.getBottom() - slot.getWidth() * 0.5f - t * (slot.getHeight() - slot.getWidth());
      g.setGradientFill(juce::ColourGradient(juce::Colour{0xffe2e4e8}, b.getCentreX() - 4, ly - 4,
                                             juce::Colour{0xff7c818a}, b.getCentreX() + 4, ly + 4, true));
      g.fillEllipse(b.getCentreX() - slot.getWidth() * 0.62f, ly - slot.getWidth() * 0.62f,
                    slot.getWidth() * 1.24f, slot.getWidth() * 1.24f);
      return;
    }
    const bool small = item_.w < 4.0f;
    const bool direct = item_.choice >= 0;
    const bool lit = direct ? index == item_.choice : (param_.getNormalisableRange().end <= 1.0f ? value_ > 0.5f : true);
    if (small || direct) {
      // A lamp-sized control: lit when on, or when it is the selected choice.
      const auto r = b.withSizeKeepingCentre(std::min(b.getWidth(), b.getHeight()) - 2.0f, std::min(b.getWidth(), b.getHeight()) - 2.0f);
      const auto col = direct ? lampColour(item_.choice < 8 ? (item_.choice < 8 ? 0 : 2) : 2) : lampColour(1);
      g.setColour(kHole);
      g.fillEllipse(r.expanded(1.5f));
      g.setColour(lit ? col : col.darker(0.85f));
      g.fillEllipse(r);
      if (lit) {
        g.setColour(col.withAlpha(0.35f));
        g.fillEllipse(r.expanded(2.5f));
      }
      return;
    }
    const auto r = b.withSizeKeepingCentre(std::min(b.getWidth(), b.getHeight()) - 1.0f, std::min(b.getWidth(), b.getHeight()) - 1.0f);
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.fillEllipse(r.translated(1.0f, 1.5f));
    g.setGradientFill(juce::ColourGradient(juce::Colour{0xffe7e9ed}, r.getX(), r.getY(), juce::Colour{0xff868b94},
                                           r.getRight(), r.getBottom(), false));
    g.fillEllipse(r);
    g.setColour(kInk.darker(0.4f));
    if (item_.step != 0) {
      g.setColour(juce::Colour{0xff16181c});
      g.setFont(juce::FontOptions(r.getHeight() * 0.5f, juce::Font::bold));
      g.drawText(item_.text, r.toNearestInt(), juce::Justification::centred);
    }
  }

  // The lamp colour shown for the current choice (also used by the owner for the lamp item).
  int index() const { return static_cast<int>(std::lround(value_)); }
  const PanelItem& item() const { return item_; }
  juce::String currentText() const { return param_.getText(param_.convertTo0to1(value_), 24); }

 private:
  juce::RangedAudioParameter& param_;
  PanelItem item_;
  float value_ = 0.0f;
  juce::ParameterAttachment attachment_;
};

// An indicator light that shows the current choice of a parameter in the hardware's colours.
class PanelEditor::LampComp : public juce::Component {
 public:
  explicit LampComp(juce::RangedAudioParameter& param)
      : isToggle_(param.getNormalisableRange().end <= 1.0f), attachment_(param, [this](float v) {
          value_ = v;
          repaint();
        }) {
    attachment_.sendInitialUpdate();
  }
  void paint(juce::Graphics& g) override {
    const auto r = getLocalBounds().toFloat().reduced(1.0f);
    const auto col = isToggle_ ? lampColour(1) : lampColour(static_cast<int>(std::lround(value_)));
    const bool lit = !isToggle_ || value_ > 0.5f;
    g.setColour(kHole);
    g.fillEllipse(r.expanded(1.0f));
    g.setColour(lit ? col : col.darker(0.85f));
    g.fillEllipse(r);
    if (lit) {
      g.setColour(col.withAlpha(0.3f));
      g.fillEllipse(r.expanded(2.5f));
    }
  }

 private:
  bool isToggle_;
  float value_ = 0.0f;
  juce::ParameterAttachment attachment_;
};

// One row in the strip of parameters the panel does not place.
struct PanelEditor::Extra {
  juce::Label label;
  juce::Slider slider;
  juce::ComboBox combo;
  juce::ToggleButton toggle;
  std::unique_ptr<juce::SliderParameterAttachment> sliderAttachment;
  std::unique_ptr<juce::ComboBoxParameterAttachment> comboAttachment;
  std::unique_ptr<juce::ButtonParameterAttachment> toggleAttachment;
};

PanelEditor::PanelEditor(juce::AudioProcessor& processor, const PanelLayout& layout)
    : juce::AudioProcessorEditor(processor), layout_(layout), look_(std::make_unique<Look>()) {
  setLookAndFeel(look_.get());
  panelHeightPx_ = static_cast<int>(std::lround(layout.heightMm * kPixelsPerMm));
  const int width = static_cast<int>(std::lround(layout.widthMm * kPixelsPerMm));

  // Lamps that follow a button (the one next to it in the layout) are drawn by paint().
  for (const auto& item : layout.items) {
    switch (item.kind) {
      case PanelItemKind::Knob: {
        auto* param = find(item.param);
        auto s = std::make_unique<juce::Slider>(juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox);
        s->setRotaryParameters(juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        s->setBounds(mmRect(item.x, item.y, item.w, item.w).toNearestInt());
        if (param) {
          sliderAttachments_.push_back(std::make_unique<juce::SliderParameterAttachment>(*param, *s, nullptr));
          placed_.push_back(item.param);
        } else {
          s->setEnabled(false);
          s->setRange(0.0, 1.0);
          s->setValue(0.5, juce::dontSendNotification);
        }
        s->setPopupDisplayEnabled(true, true, this);
        addAndMakeVisible(*s);
        controls_.push_back(std::move(s));
        break;
      }
      case PanelItemKind::Slider: {
        auto* param = find(item.param);
        auto s = std::make_unique<juce::Slider>(juce::Slider::LinearVertical, juce::Slider::NoTextBox);
        s->setBounds(mmRect(item.x, item.y, item.w + 2.0f, item.h).toNearestInt());
        if (param) {
          sliderAttachments_.push_back(std::make_unique<juce::SliderParameterAttachment>(*param, *s, nullptr));
          placed_.push_back(item.param);
        }
        s->setPopupDisplayEnabled(true, true, this);
        addAndMakeVisible(*s);
        controls_.push_back(std::move(s));
        break;
      }
      case PanelItemKind::Button:
      case PanelItemKind::Switch: {
        auto* param = find(item.param);
        if (!param) break;
        placed_.push_back(item.param);
        auto b = std::make_unique<ParamButton>(*param, item);
        const float h = item.kind == PanelItemKind::Switch ? item.w * 1.5f : item.w;
        b->setBounds(mmRect(item.x, item.y, item.w, h).toNearestInt());
        addAndMakeVisible(*b);
        controls_.push_back(std::move(b));
        break;
      }
      case PanelItemKind::Lamp: {
        if (auto* param = find(item.param)) {
          auto l = std::make_unique<LampComp>(*param);
          l->setBounds(mmRect(item.x, item.y, item.w, item.w).toNearestInt());
          addAndMakeVisible(*l);
          controls_.push_back(std::move(l));
        }
        break;
      }
      default:
        break;
    }
  }

  buildExtras(panelHeightPx_);
  int extraRows = 0;
  const int columns = std::max(1, width / 230);
  if (!extras_.empty()) extraRows = (static_cast<int>(extras_.size()) + columns - 1) / columns;
  setSize(width, panelHeightPx_ + (extras_.empty() ? 0 : 34 + extraRows * 26));
  for (size_t i = 0; i < extras_.size(); ++i) {
    const int col = static_cast<int>(i) % columns, row = static_cast<int>(i) / columns;
    const int x = 8 + col * (width - 16) / columns, w = (width - 16) / columns - 6;
    const int y = panelHeightPx_ + 30 + row * 26;
    auto& e = *extras_[i];
    e.label.setBounds(x, y, w * 2 / 5, 22);
    const juce::Rectangle<int> c(x + w * 2 / 5, y, w * 3 / 5, 22);
    e.slider.setBounds(c);
    e.combo.setBounds(c);
    e.toggle.setBounds(c);
  }
}

PanelEditor::~PanelEditor() { setLookAndFeel(nullptr); }

juce::RangedAudioParameter* PanelEditor::find(const juce::String& id) const {
  if (id.isEmpty()) return nullptr;
  for (auto* p : getAudioProcessor()->getParameters()) {
    if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(p)) {
      if (r->getParameterID() == id) return r;
    }
  }
  return nullptr;
}

juce::Rectangle<float> PanelEditor::mmRect(float x, float y, float w, float h) const {
  return juce::Rectangle<float>(w * kPixelsPerMm, h * kPixelsPerMm)
      .withCentre({x * kPixelsPerMm, y * kPixelsPerMm});
}

void PanelEditor::buildExtras(int) {
  std::set<juce::String> placed;
  for (const auto& id : placed_) placed.insert(id);
  for (auto* p : getAudioProcessor()->getParameters()) {
    auto* r = dynamic_cast<juce::RangedAudioParameter*>(p);
    if (!r || placed.count(r->getParameterID())) continue;
    auto e = std::make_unique<Extra>();
    e->label.setText(r->getName(24), juce::dontSendNotification);
    e->label.setColour(juce::Label::textColourId, kInk);
    e->label.setFont(juce::FontOptions(12.5f));
    addAndMakeVisible(e->label);
    const bool isChoice = dynamic_cast<juce::AudioParameterChoice*>(r) != nullptr;
    const bool isBool = dynamic_cast<juce::AudioParameterBool*>(r) != nullptr;
    if (isChoice) {
      e->combo.addItemList(static_cast<juce::AudioParameterChoice*>(r)->choices, 1);
      e->comboAttachment = std::make_unique<juce::ComboBoxParameterAttachment>(*r, e->combo, nullptr);
      addAndMakeVisible(e->combo);
    } else if (isBool) {
      e->toggleAttachment = std::make_unique<juce::ButtonParameterAttachment>(*r, e->toggle, nullptr);
      e->toggle.setColour(juce::ToggleButton::textColourId, kInk);
      addAndMakeVisible(e->toggle);
    } else {
      e->slider.setSliderStyle(juce::Slider::LinearHorizontal);
      e->slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 20);
      e->slider.setNumDecimalPlacesToDisplay(2);
      e->slider.setColour(juce::Slider::textBoxTextColourId, kInk);
      e->slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
      e->sliderAttachment = std::make_unique<juce::SliderParameterAttachment>(*r, e->slider, nullptr);
      addAndMakeVisible(e->slider);
    }
    extras_.push_back(std::move(e));
  }
}

void PanelEditor::paint(juce::Graphics& g) {
  const int widthPx = getWidth();
  g.fillAll(juce::Colour{0xff17191c});

  // The placeholder panel. A background image will replace this.
  const auto panel = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(widthPx), static_cast<float>(panelHeightPx_));
  g.setGradientFill(juce::ColourGradient(kPanel.brighter(0.05f), 0.0f, 0.0f, kPanel.darker(0.15f), 0.0f,
                                         static_cast<float>(panelHeightPx_), false));
  g.fillRect(panel);
  g.setColour(kPanelEdge);
  g.drawRect(panel, 1.0f);

  auto fitted = [&](const juce::String& text, juce::Rectangle<float> r, float size, juce::Colour c) {
    g.setColour(c);
    g.setFont(juce::FontOptions(size, juce::Font::bold));
    g.drawFittedText(text, r.toNearestInt(), juce::Justification::centred, 2, 0.7f);
  };

  // Decoration first (sockets, lamps, printed labels), then the live controls on top.
  for (size_t n = 0; n < layout_.items.size(); ++n) {
    const auto& item = layout_.items[n];
    switch (item.kind) {
      case PanelItemKind::Jack: {
        const auto r = mmRect(item.x, item.y, item.w, item.w);
        g.setColour(item.output ? juce::Colour{0xff5a5e66} : juce::Colour{0xff32363c});
        g.fillEllipse(r);
        g.setColour(kMetal);
        g.drawEllipse(r.reduced(1.0f), 1.6f);
        g.setColour(kHole);
        g.fillEllipse(r.reduced(r.getWidth() * 0.3f));
        break;
      }
      case PanelItemKind::Lamp: {
        if (!item.param.empty()) break;  // live lamps are components
        const auto r = mmRect(item.x, item.y, item.w, item.w);
        g.setColour(kHole);
        g.fillEllipse(r);
        g.setColour(juce::Colour{0xff2c3036});
        g.fillEllipse(r.reduced(2.0f));
        break;
      }
      case PanelItemKind::Text: {
        const auto r = mmRect(item.x, item.y, 24.0f, 4.0f);
        fitted(item.text, r, 11.5f, kInk);
        break;
      }
      default:
        break;
    }
  }

  // The current choice, printed under buttons that ask for it.
  for (auto& c : controls_) {
    if (auto* b = dynamic_cast<ParamButton*>(c.get())) {
      if (!b->item().showValue) continue;
      auto r = b->getBounds().toFloat().withTrimmedTop(b->getHeight() - 1.0f).withHeight(14.0f).expanded(11.0f, 0.0f).translated(0.0f, 9.0f);
      r.setX(std::clamp(r.getX(), 1.0f, static_cast<float>(widthPx) - r.getWidth() - 1.0f));
      fitted(b->currentText(), r, 9.5f, kDim.brighter(0.5f));
    }
  }

  // Strip below the panel.
  if (!extras_.empty()) {
    g.setColour(kInk);
    g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    g.drawText("Plugin controls (no hardware equivalent)", 8, panelHeightPx_ + 6, widthPx - 16, 20,
               juce::Justification::centredLeft);
  }
}

}  // namespace lambda
