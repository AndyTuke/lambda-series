# Upstream Stages DSP, compiled as-is from the pinned submodule. Only the segment
# generator and the clock (ramp) extractor it uses are built: no UI, drivers,
# chaining over the serial link or settings.
add_library(lambda_stages_dsp STATIC
  ${LAMBDA_UPSTREAM_DIR}/stages/segment_generator.cc
  ${LAMBDA_UPSTREAM_DIR}/stages/resources.cc
  ${LAMBDA_UPSTREAM_DIR}/tides2/ramp/ramp_extractor.cc)
target_link_libraries(lambda_stages_dsp PUBLIC lambda_stmlib)
if(MSVC)
  target_compile_options(lambda_stages_dsp PRIVATE /w /FIcstdio)
else()
  target_compile_options(lambda_stages_dsp PRIVATE -w -include cstdio)
endif()

# Our adapter: implements lambda::Module on top of SegmentGenerator.
add_library(lambda_stages STATIC stages_module.cc stages_panel.cc)
target_link_libraries(lambda_stages PUBLIC lambda_core lambda_stages_dsp)

if(LAMBDA_BUILD_TESTS)
  add_executable(lambda_stages_smoke test/smoke_test.cc)
  target_link_libraries(lambda_stages_smoke PRIVATE lambda_stages)
  add_test(NAME stages_smoke COMMAND lambda_stages_smoke)
endif()

# The plugin (VST3 and CLAP). Defined by lambda-shell, which exists only when JUCE is found.
if(COMMAND lambda_add_module_plugin)
  # Segment Generator (working title), built on the Stages adapter: six envelope / LFO
  # channels, each with an audio output and a modulation output.
  lambda_add_module_plugin(lambda_segment_generator
    PRODUCT_NAME "Segment Generator"
    BUNDLE_ID com.transwarp.lambda.segmentgenerator
    MANUFACTURER_CODE Twdp PLUGIN_CODE Lsg1
    CLAP_ID "com.transwarp.lambda.segment-generator"
    CLAP_FEATURES instrument utility
    SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/plugin.cc
    ADAPTER lambda_stages
    MIDI_OUT)
endif()
