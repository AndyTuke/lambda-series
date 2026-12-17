# Upstream Marbles DSP, compiled as-is from the pinned submodule. Only the random
# generators, the clock (ramp) extractor and the lookup tables are built: no UI,
# drivers, calibration or settings storage.
set(MARBLES_DIR ${LAMBDA_UPSTREAM_DIR}/marbles)
add_library(lambda_marbles_dsp STATIC
  ${MARBLES_DIR}/random/t_generator.cc
  ${MARBLES_DIR}/random/x_y_generator.cc
  ${MARBLES_DIR}/random/output_channel.cc
  ${MARBLES_DIR}/random/quantizer.cc
  ${MARBLES_DIR}/random/lag_processor.cc
  ${MARBLES_DIR}/random/discrete_distribution_quantizer.cc
  ${MARBLES_DIR}/ramp/ramp_extractor.cc
  ${MARBLES_DIR}/resources.cc)
target_link_libraries(lambda_marbles_dsp PUBLIC lambda_stmlib)
if(MSVC)
  target_compile_options(lambda_marbles_dsp PRIVATE /w /FIcstdio)
else()
  target_compile_options(lambda_marbles_dsp PRIVATE -w -include cstdio)
endif()

# Our adapter: implements lambda::Module on top of TGenerator and XYGenerator.
add_library(lambda_marbles STATIC marbles_module.cc marbles_panel.cc)
target_link_libraries(lambda_marbles PUBLIC lambda_core lambda_marbles_dsp)

if(LAMBDA_BUILD_TESTS)
  add_executable(lambda_marbles_smoke test/smoke_test.cc)
  target_link_libraries(lambda_marbles_smoke PRIVATE lambda_marbles)
  add_test(NAME marbles_smoke COMMAND lambda_marbles_smoke)
endif()

# The plugin (VST3 and CLAP). Defined by lambda-shell, which exists only when JUCE is found.
if(COMMAND lambda_add_module_plugin)
  # Random Sampler (working title), built on the Marbles adapter: random gates and voltages.
  lambda_add_module_plugin(lambda_random_sampler
    PRODUCT_NAME "Random Sampler"
    BUNDLE_ID com.transwarp.lambda.randomsampler
    MANUFACTURER_CODE Twdp PLUGIN_CODE Lrs1
    CLAP_ID "com.transwarp.lambda.random-sampler"
    CLAP_FEATURES instrument utility
    SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/plugin.cc
    ADAPTER lambda_marbles
    MIDI_OUT)
endif()
