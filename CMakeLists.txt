cmake_minimum_required(VERSION 3.16)
project(Echomancer LANGUAGES CXX)

add_library(echomancer_pitch src/pitch_shift.cpp)
target_include_directories(echomancer_pitch PUBLIC src)
target_compile_features(echomancer_pitch PUBLIC cxx_std_17)

include(CTest)
if(BUILD_TESTING)
  add_executable(pitch_test tests/pitch_test.cpp)
  target_link_libraries(pitch_test PRIVATE echomancer_pitch)
  add_test(NAME pitch_shift COMMAND pitch_test)
endif()
