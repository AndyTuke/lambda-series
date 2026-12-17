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

# Macro Oscillator (working title), built on the Plaits adapter.
juce_add_plugin(lambda_macro_osc
  PRODUCT_NAME "Macro Oscillator"
  COMPANY_NAME "Transwarp Development Project"
  BUNDLE_ID com.transwarp.lambda.macroosc
  PLUGIN_MANUFACTURER_CODE Twdp
  PLUGIN_CODE Lmo1
  FORMATS VST3 Standalone
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(lambda_macro_osc PRIVATE src/MacroOscPlugin.cc)
target_link_libraries(lambda_macro_osc
  PRIVATE lambda_plugin_shell lambda_plaits
  PUBLIC juce::juce_recommended_config_flags)

clap_juce_extensions_plugin(TARGET lambda_macro_osc
  CLAP_ID "com.transwarp.lambda.macro-oscillator"
  CLAP_FEATURES instrument synthesizer)

if(LAMBDA_BUILD_TESTS)
  # Headless host-style test of the shell, using the Plaits module.
  add_executable(lambda_shell_test test/shell_test.cc)
  target_link_libraries(lambda_shell_test PRIVATE
    lambda_plugin_shell lambda_plaits juce::juce_recommended_config_flags)
  add_test(NAME plugin_shell COMMAND lambda_shell_test)
endif()
