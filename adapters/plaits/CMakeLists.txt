# Upstream Plaits DSP, compiled as-is from the pinned submodule.
file(GLOB_RECURSE LAMBDA_PLAITS_DSP_SOURCES CONFIGURE_DEPENDS
  ${LAMBDA_UPSTREAM_DIR}/plaits/dsp/*.cc)

add_library(lambda_plaits_dsp STATIC
  ${LAMBDA_PLAITS_DSP_SOURCES}
  ${LAMBDA_UPSTREAM_DIR}/plaits/resources.cc)
target_link_libraries(lambda_plaits_dsp PUBLIC lambda_stmlib)
# plaits/user_data.h uses printf under TEST without including <cstdio>. Force the
# include here rather than patching the upstream submodule.
if(MSVC)
  target_compile_options(lambda_plaits_dsp PRIVATE /w /FIcstdio)
else()
  target_compile_options(lambda_plaits_dsp PRIVATE -w -include cstdio)
endif()

# Our adapter: implements lambda::Module on top of plaits::Voice.
add_library(lambda_plaits STATIC plaits_module.cc)
target_link_libraries(lambda_plaits PUBLIC lambda_core lambda_plaits_dsp)

if(LAMBDA_BUILD_TESTS)
  add_executable(lambda_plaits_smoke test/smoke_test.cc)
  target_link_libraries(lambda_plaits_smoke PRIVATE lambda_plaits)
  add_test(NAME plaits_smoke COMMAND lambda_plaits_smoke)
endif()
