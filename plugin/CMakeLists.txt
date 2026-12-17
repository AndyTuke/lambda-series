# The plugin shell: one generic JUCE processor that hosts any lambda::Module.
# JUCE lives only here. core and adapters stay JUCE-free.

# An INTERFACE library: each plugin (and the test) compiles ModuleProcessor.cc
# itself. A static library would drag JUCE's module code into the link twice.
add_library(lambda_plugin_shell INTERFACE)
target_sources(lambda_plugin_shell INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src/ModuleProcessor.cc)
target_include_directories(lambda_plugin_shell INTERFACE src)
target_link_libraries(lambda_plugin_shell
  INTERFACE lambda_core
            juce::juce_audio_processors
            juce::juce_audio_utils)
target_compile_definitions(lambda_plugin_shell INTERFACE
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0)

# One plugin product: the generic shell plus one module adapter, as VST3 and CLAP.
#   lambda_add_module_plugin(<target> PRODUCT_NAME <name> BUNDLE_ID <id>
#     MANUFACTURER_CODE <4 chars> PLUGIN_CODE <4 chars> CLAP_ID <id> CLAP_FEATURES <features>
#     SOURCE <file> ADAPTER <library> [MIDI_OUT])
function(lambda_add_module_plugin target)
  cmake_parse_arguments(P "MIDI_OUT" "PRODUCT_NAME;BUNDLE_ID;MANUFACTURER_CODE;PLUGIN_CODE;CLAP_ID;SOURCE;ADAPTER" "CLAP_FEATURES" ${ARGN})
  if(P_MIDI_OUT)
    set(_midi_out TRUE)
  else()
    set(_midi_out FALSE)
  endif()
  juce_add_plugin(${target}
    PRODUCT_NAME "${P_PRODUCT_NAME}"
    COMPANY_NAME "Transwarp Development Project"
    BUNDLE_ID ${P_BUNDLE_ID}
    PLUGIN_MANUFACTURER_CODE ${P_MANUFACTURER_CODE}
    PLUGIN_CODE ${P_PLUGIN_CODE}
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT ${_midi_out}
    COPY_PLUGIN_AFTER_BUILD FALSE)
  target_sources(${target} PRIVATE ${P_SOURCE})
  target_link_libraries(${target}
    PRIVATE lambda_plugin_shell ${P_ADAPTER}
    PUBLIC juce::juce_recommended_config_flags)
  clap_juce_extensions_plugin(TARGET ${target}
    CLAP_ID "${P_CLAP_ID}"
    CLAP_FEATURES ${P_CLAP_FEATURES})
endfunction()

# Macro Oscillator (working title), built on the Plaits adapter.
lambda_add_module_plugin(lambda_macro_osc
  PRODUCT_NAME "Macro Oscillator"
  BUNDLE_ID com.transwarp.lambda.macroosc
  MANUFACTURER_CODE Twdp PLUGIN_CODE Lmo1
  CLAP_ID "com.transwarp.lambda.macro-oscillator"
  CLAP_FEATURES instrument synthesizer
  SOURCE src/MacroOscPlugin.cc
  ADAPTER lambda_plaits)

# Poly Slope Generator (working title), built on the Tides 2 adapter. Its outputs are
# modulation: audio-rate CV on the output buses and MIDI CC for host modulation.
lambda_add_module_plugin(lambda_poly_slope
  PRODUCT_NAME "Poly Slope Generator"
  BUNDLE_ID com.transwarp.lambda.polyslope
  MANUFACTURER_CODE Twdp PLUGIN_CODE Lps1
  CLAP_ID "com.transwarp.lambda.poly-slope-generator"
  CLAP_FEATURES instrument utility
  SOURCE src/PolySlopePlugin.cc
  ADAPTER lambda_tides2
  MIDI_OUT)

# Segment Generator (working title), built on the Stages adapter: six envelope / LFO
# channels, each with an audio output and a modulation output.
lambda_add_module_plugin(lambda_segment_generator
  PRODUCT_NAME "Segment Generator"
  BUNDLE_ID com.transwarp.lambda.segmentgenerator
  MANUFACTURER_CODE Twdp PLUGIN_CODE Lsg1
  CLAP_ID "com.transwarp.lambda.segment-generator"
  CLAP_FEATURES instrument utility
  SOURCE src/SegmentGeneratorPlugin.cc
  ADAPTER lambda_stages
  MIDI_OUT)

# Random Sampler (working title), built on the Marbles adapter: random gates and voltages.
lambda_add_module_plugin(lambda_random_sampler
  PRODUCT_NAME "Random Sampler"
  BUNDLE_ID com.transwarp.lambda.randomsampler
  MANUFACTURER_CODE Twdp PLUGIN_CODE Lrs1
  CLAP_ID "com.transwarp.lambda.random-sampler"
  CLAP_FEATURES instrument utility
  SOURCE src/RandomSamplerPlugin.cc
  ADAPTER lambda_marbles
  MIDI_OUT)

if(LAMBDA_BUILD_TESTS)
  # Headless host-style test of the shell, using the Plaits module.
  add_executable(lambda_shell_test test/shell_test.cc)
  target_link_libraries(lambda_shell_test PRIVATE
    lambda_plugin_shell lambda_plaits juce::juce_recommended_config_flags)
  add_test(NAME plugin_shell COMMAND lambda_shell_test)
endif()
