add_library(echomancer_cli cli.cpp cli.h)
target_include_directories(echomancer_cli PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(echomancer_cli PRIVATE echomancer_pitch Boost::program_options)

add_executable(echomancer main.cpp)
target_link_libraries(echomancer PRIVATE echomancer_cli)
