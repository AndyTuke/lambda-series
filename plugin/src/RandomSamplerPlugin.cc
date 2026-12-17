// Random Sampler (working title): the Marbles adapter as a plugin.
#include <memory>

#include "../../adapters/marbles/marbles_module.h"
#include "ModuleProcessor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
  return new lambda::ModuleProcessor(std::make_unique<lambda::MarblesModule>());
}
