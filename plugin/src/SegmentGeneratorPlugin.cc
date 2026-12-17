// Segment Generator (working title): the Stages adapter as a plugin.
#include <memory>

#include "../../adapters/stages/stages_module.h"
#include "ModuleProcessor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
  return new lambda::ModuleProcessor(std::make_unique<lambda::StagesModule>());
}
