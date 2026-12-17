# Upstream Tides 2 DSP, compiled as-is from the pinned submodule. Only the
# signal-generation files and the clock (ramp) extractor are built: no UI, drivers or settings.
add_library(lambda_tides2_dsp STATIC
  ${LAMBDA_UPSTREAM_DIR}/tides2/poly_slope_generator.cc
  ${LAMBDA_UPSTREAM_DIR}/tides2/ramp/ramp_extractor.cc
  ${LAMBDA_UPSTREAM_DIR}/tides2/resources.cc)
target_link_libraries(lambda_tides2_dsp PUBLIC lambda_stmlib)
if(MSVC)
  target_compile_options(lambda_tides2_dsp PRIVATE /w /FIcstdio)
else()
  target_compile_options(lambda_tides2_dsp PRIVATE -w -include cstdio)
endif()

# Our adapter: implements lambda::Module on top of PolySlopeGenerator.
add_library(lambda_tides2 STATIC tides2_module.cc)
target_link_libraries(lambda_tides2 PUBLIC lambda_core lambda_tides2_dsp)

if(LAMBDA_BUILD_TESTS)
  add_executable(lambda_tides2_smoke test/smoke_test.cc)
  target_link_libraries(lambda_tides2_smoke PRIVATE lambda_tides2)
  add_test(NAME tides2_smoke COMMAND lambda_tides2_smoke)
endif()
