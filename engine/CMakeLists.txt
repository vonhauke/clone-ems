add_library(monza_engine STATIC
  src/version.cpp
  src/matrix.cpp
  src/vco.cpp
  src/noise.cpp
  src/output_channel.cpp
  src/input_amp.cpp
  src/meter.cpp
  src/oversampler.cpp
  src/filter.cpp
  src/ring_mod.cpp
  src/envelope.cpp
  src/spring_reverb.cpp
  src/key_sequencer.cpp
  src/engine.cpp)
target_include_directories(monza_engine PUBLIC include)
target_compile_features(monza_engine PUBLIC cxx_std_17)
set_target_properties(monza_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_library(monza_measure STATIC measure/measure.cpp)
target_include_directories(monza_measure PUBLIC measure)
target_link_libraries(monza_measure PUBLIC monza_engine)

add_executable(monza_medicoes ../tools/medicoes/main.cpp)
target_link_libraries(monza_medicoes PRIVATE monza_measure)

if(MONZA_BUILD_TESTS)
  FetchContent_Declare(catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.5.4
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(catch2)
  add_executable(monza_tests tests/test_smoke.cpp tests/test_matrix.cpp tests/test_factory.cpp tests/test_oscillators.cpp tests/test_filter_ring.cpp tests/test_envelope_reverb.cpp tests/test_key_sequencer.cpp)
  target_link_libraries(monza_tests PRIVATE monza_measure Catch2::Catch2WithMain)
  add_test(NAME monza_tests COMMAND monza_tests)
endif()
