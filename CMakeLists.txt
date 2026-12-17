cmake_minimum_required(VERSION 3.22)

project(lambda_series VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(LAMBDA_BUILD_TESTS "Build the adapter smoke tests" ON)
option(LAMBDA_BUILD_PLUGINS "Build the VST3/CLAP plugins (needs JUCE)" ON)

# One shared JUCE checkout for every project, found through JUCE_PATH (the same
# variable the mu family uses). Its version must match juce-version.txt.
set(LAMBDA_JUCE_DIR "$ENV{JUCE_PATH}" CACHE PATH "Shared JUCE checkout")

set(LAMBDA_UPSTREAM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/eurorack")

if(NOT EXISTS "${LAMBDA_UPSTREAM_DIR}/stmlib/stmlib.h")
  message(FATAL_ERROR
    "Upstream sources are missing. Run:\n"
    "  git submodule update --init --depth 1 third_party/eurorack\n"
    "  git -C third_party/eurorack submodule update --init --depth 1 stmlib")
endif()

if(LAMBDA_BUILD_TESTS)
  enable_testing()
endif()

add_subdirectory(cmake/upstream)
add_subdirectory(core)
add_subdirectory(adapters/plaits)
add_subdirectory(adapters/tides2)
add_subdirectory(adapters/stages)
add_subdirectory(adapters/marbles)

if(LAMBDA_BUILD_PLUGINS)
  if(EXISTS "${LAMBDA_JUCE_DIR}/CMakeLists.txt")
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/juce-version.txt" LAMBDA_JUCE_PIN)
    string(STRIP "${LAMBDA_JUCE_PIN}" LAMBDA_JUCE_PIN)
    add_subdirectory("${LAMBDA_JUCE_DIR}" JUCE)
    get_directory_property(LAMBDA_JUCE_FOUND DIRECTORY "${LAMBDA_JUCE_DIR}" DEFINITION JUCE_VERSION)
    if(NOT LAMBDA_JUCE_FOUND VERSION_EQUAL LAMBDA_JUCE_PIN)
      message(FATAL_ERROR "JUCE at ${LAMBDA_JUCE_DIR} is ${LAMBDA_JUCE_FOUND} but juce-version.txt pins ${LAMBDA_JUCE_PIN}.")
    endif()
    add_subdirectory(third_party/clap-juce-extensions EXCLUDE_FROM_ALL)
    add_subdirectory(plugin)
  else()
    message(WARNING "JUCE not found (set JUCE_PATH or LAMBDA_JUCE_DIR). Plugins will not be built.")
  endif()
endif()
