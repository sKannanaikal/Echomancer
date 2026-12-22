cmake_minimum_required(VERSION 3.16)
project(Echomancer LANGUAGES CXX)

include(CTest)
add_subdirectory(src)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
