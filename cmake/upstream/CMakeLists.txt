# Shared upstream library code (stmlib) compiled once for all module adapters.
#
# TEST is upstream's own switch for desktop builds. It replaces the ARM inline
# assembly in stmlib (Clip16, Sqrt and so on) with portable C++, and empties the
# IN_RAM section attribute. It must be PUBLIC because the switch is read from
# stmlib headers included by the module code.

add_library(lambda_stmlib STATIC
  ${LAMBDA_UPSTREAM_DIR}/stmlib/dsp/atan.cc
  ${LAMBDA_UPSTREAM_DIR}/stmlib/dsp/units.cc
  ${LAMBDA_UPSTREAM_DIR}/stmlib/utils/random.cc
)

target_include_directories(lambda_stmlib SYSTEM PUBLIC ${LAMBDA_UPSTREAM_DIR})
target_compile_definitions(lambda_stmlib PUBLIC TEST)

# Windows only defines M_PI and friends in <cmath> when this is set. Upstream
# headers use M_PI, so set it here rather than patching them.
if(WIN32)
  target_compile_definitions(lambda_stmlib PUBLIC _USE_MATH_DEFINES)
endif()

# Upstream code is not ours to warn about.
if(MSVC)
  target_compile_options(lambda_stmlib PRIVATE /w)
else()
  target_compile_options(lambda_stmlib PRIVATE -w)
endif()
