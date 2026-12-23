add_library(echomancer_cli cli.cpp cli.h stream.cpp stream.h)
target_include_directories(echomancer_cli PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(echomancer_cli PRIVATE echomancer_pipewire echomancer_pitch Boost::program_options)
