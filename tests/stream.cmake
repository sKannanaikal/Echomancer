# Two full blocks and one final float. Neutral must preserve every byte.
string(REPEAT "abcd" 513 samples)
set(input "${CMAKE_CURRENT_BINARY_DIR}/stream-input.raw")
file(WRITE "${input}" "${samples}")
execute_process(COMMAND "${APP}" --stream INPUT_FILE "${input}"
                OUTPUT_VARIABLE output RESULT_VARIABLE status)
file(REMOVE "${input}")
if(NOT status EQUAL 0 OR NOT output STREQUAL samples)
  message(FATAL_ERROR "Neutral processing changed the stream")
endif()
