add_executable(pitch_test pitch_test.cpp)
target_link_libraries(pitch_test PRIVATE echomancer_pitch)
add_test(NAME pitch_shift COMMAND pitch_test)

add_test(NAME app_help COMMAND echomancer --help)
add_test(NAME app_invalid_shift COMMAND echomancer --stream 13)
set_tests_properties(app_invalid_shift PROPERTIES WILL_FAIL TRUE)
add_test(NAME app_stream COMMAND ${CMAKE_COMMAND}
  -DAPP=$<TARGET_FILE:echomancer> -P ${CMAKE_CURRENT_SOURCE_DIR}/stream.cmake)
