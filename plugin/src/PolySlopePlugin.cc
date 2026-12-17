// Poly Slope Generator (working title): the Tides 2 adapter as a plugin.
#include <memory>

#include "../../adapters/tides2/tides2_module.h"
#include "ModuleProcessor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
  return new lambda::ModuleProcessor(std::make_unique<lambda::Tides2Module>());
}
