// The plugin editor for a module that describes its front panel (lambda::PanelLayout):
// every control sits where it does on the hardware, drawn on a placeholder panel. Any
// parameter the panel has no control for is listed in a strip below, so nothing is
// unreachable. A background panel image can be added later behind the same layout.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <memory>
#include <vector>

#include "lambda/panel_layout.h"

namespace lambda {

class PanelEditor : public juce::AudioProcessorEditor {
 public:
  PanelEditor(juce::AudioProcessor& processor, const PanelLayout& layout);
  ~PanelEditor() override;

  void paint(juce::Graphics& g) override;
  void resized() override {}

  static constexpr float kPixelsPerMm = 7.0f;

 private:
  class Look;
  class ParamButton;
  class LampComp;
  struct Extra;

  juce::RangedAudioParameter* find(const juce::String& id) const;
  juce::Rectangle<float> mmRect(float x, float y, float w, float h) const;
  void buildExtras(int top);

  const PanelLayout& layout_;
  std::unique_ptr<Look> look_;
  std::vector<std::unique_ptr<juce::Component>> controls_;
  std::vector<std::unique_ptr<juce::SliderParameterAttachment>> sliderAttachments_;
  std::vector<std::unique_ptr<Extra>> extras_;
  std::vector<juce::String> placed_;
  int panelHeightPx_ = 0;
};

}  // namespace lambda
