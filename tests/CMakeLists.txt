include(GoogleTest)
add_executable(echomancer_tests pitch_test.cpp cli_test.cpp audio_queue_test.cpp)
target_link_libraries(echomancer_tests PRIVATE
  echomancer_pitch echomancer_pipewire echomancer_cli GTest::gtest_main)
gtest_discover_tests(echomancer_tests)
