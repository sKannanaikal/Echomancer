#pragma once

#include <cstdio>

namespace echomancer {

enum class Action { Continue, Stop, Error };

/// @brief Read available terminal commands without waiting for a new line.
Action update_pitch(int fd, int& shift, std::FILE* errors);

/// @brief Process mono 48 kHz float32 audio until EOF or a stop command.
/// @param controls Borrowed nonblocking descriptor for +, -, 0 and q, or -1 to disable.
/// @return Zero on success or one on an audio or control I/O failure.
int process_stream(int semitones, std::FILE* input, std::FILE* output, std::FILE* errors,
                   int controls = -1);

}  // namespace echomancer
