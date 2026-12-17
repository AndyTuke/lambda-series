add_library(lambda_core STATIC rate_block_adapter.cc)
target_include_directories(lambda_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(lambda_core PUBLIC cxx_std_17)

if(LAMBDA_BUILD_TESTS)
  add_executable(lambda_rate_block_test test/rate_block_test.cc)
  target_link_libraries(lambda_rate_block_test PRIVATE lambda_core)
  add_test(NAME rate_block COMMAND lambda_rate_block_test)
endif()
