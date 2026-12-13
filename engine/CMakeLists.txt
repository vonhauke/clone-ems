add_library(monza_engine STATIC src/version.cpp)
target_include_directories(monza_engine PUBLIC include)
target_compile_features(monza_engine PUBLIC cxx_std_17)

if(MONZA_BUILD_TESTS)
  FetchContent_Declare(catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.5.4
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(catch2)
  add_executable(monza_tests tests/test_smoke.cpp)
  target_link_libraries(monza_tests PRIVATE monza_engine Catch2::Catch2WithMain)
  enable_testing()
  add_test(NAME monza_tests COMMAND monza_tests)
endif()
