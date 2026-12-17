# The plugin shell: one generic JUCE processor that hosts any lambda::Module.
# JUCE lives only here. lambda-core and the module code stay JUCE-free.
# Each product folder (lambda-<module>) defines its own plugin target with
# lambda_add_module_plugin below.

# An INTERFACE library: each plugin (and the test) compiles ModuleProcessor.cc
# itself. A static library would drag JUCE's module code into the link twice.
add_library(lambda_plugin_shell INTERFACE)
target_sources(lambda_plugin_shell INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src/ModuleProcessor.cc
                                          ${CMAKE_CURRENT_SOURCE_DIR}/src/PanelEditor.cc)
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

if(LAMBDA_BUILD_TESTS)
  # Headless host-style test of the shell, using the Plaits module.
  add_executable(lambda_shell_test test/shell_test.cc)
  target_link_libraries(lambda_shell_test PRIVATE
    lambda_plugin_shell lambda_plaits juce::juce_recommended_config_flags)
  add_test(NAME plugin_shell COMMAND lambda_shell_test)

  # Renders every product's editor to a PNG for a visual check of the panel layouts.
  add_executable(lambda_panel_snapshot test/panel_snapshot.cc)
  target_link_libraries(lambda_panel_snapshot PRIVATE
    lambda_plugin_shell lambda_plaits lambda_tides2 lambda_stages lambda_marbles
    juce::juce_recommended_config_flags)
endif()
