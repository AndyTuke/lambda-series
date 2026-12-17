cmake_minimum_required(VERSION 3.22)

project(lambda_series VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(LAMBDA_BUILD_TESTS "Build the adapter smoke tests" ON)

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
