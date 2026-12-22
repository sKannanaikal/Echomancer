add_subdirectory(pitch_shift)
add_subdirectory(app)

add_executable(echomancer main.cpp)
target_link_libraries(echomancer PRIVATE echomancer_cli)
