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
add_library(lambda_stages STATIC stages_module.cc)
target_link_libraries(lambda_stages PUBLIC lambda_core lambda_stages_dsp)

if(LAMBDA_BUILD_TESTS)
  add_executable(lambda_stages_smoke test/smoke_test.cc)
  target_link_libraries(lambda_stages_smoke PRIVATE lambda_stages)
  add_test(NAME stages_smoke COMMAND lambda_stages_smoke)
endif()
