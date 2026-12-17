// Renders each product's editor to a PNG, to check the panel layouts by eye without a host.
//   lambda_panel_snapshot <output-folder>
#include <juce_audio_processors/juce_audio_processors.h>

#include <cstdio>
#include <memory>

#include "../../lambda-marbles/marbles_module.h"
#include "../../lambda-plaits/plaits_module.h"
#include "../../lambda-stages/stages_module.h"
#include "../../lambda-tides2/tides2_module.h"
#include "ModuleProcessor.h"

namespace {

bool snapshot(std::unique_ptr<lambda::Module> module, const juce::File& file) {
  lambda::ModuleProcessor processor(std::move(module));
  std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
  if (!editor) return false;
  const juce::Image image = editor->createComponentSnapshot(editor->getLocalBounds(), true, 1.0f);
  file.deleteFile();
  juce::FileOutputStream out(file);
  if (!out.openedOk()) return false;
  juce::PNGImageFormat png;
  const bool ok = png.writeImageToStream(image, out);
  std::printf("%s  %dx%d  %s\n", ok ? "wrote" : "FAILED", image.getWidth(), image.getHeight(),
              file.getFullPathName().toRawUTF8());
  return ok;
}

}  // namespace

int main(int argc, char** argv) {
  juce::ScopedJuceInitialiser_GUI gui;
  const juce::File dir(argc > 1 ? argv[1] : ".");
  dir.createDirectory();
  bool ok = true;
  ok &= snapshot(std::make_unique<lambda::PlaitsModule>(), dir.getChildFile("plaits.png"));
  ok &= snapshot(std::make_unique<lambda::Tides2Module>(), dir.getChildFile("tides2.png"));
  ok &= snapshot(std::make_unique<lambda::StagesModule>(), dir.getChildFile("stages.png"));
  ok &= snapshot(std::make_unique<lambda::MarblesModule>(), dir.getChildFile("marbles.png"));
  return ok ? 0 : 1;
}
