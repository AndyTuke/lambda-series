// Macro Oscillator (working title): the Plaits adapter as a plugin.
#include <memory>

#include "../../adapters/plaits/plaits_module.h"
#include "ModuleProcessor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
  return new lambda::ModuleProcessor(std::make_unique<lambda::PlaitsModule>());
}
