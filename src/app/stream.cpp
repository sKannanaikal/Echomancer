#include "stream.h"

#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <print>
#include <span>

#include "pitch_shift.h"

namespace echomancer {
namespace {
enum class Action { Continue, Stop, Error };

/// @brief Consume at most one batch per audio block so commands cannot starve audio.
Action update_pitch(int fd, int& shift, std::FILE* errors) {
  std::array<char, 64> keys;
  const auto size = ::read(fd, keys.data(), keys.size());
  if (size < 0) {
    if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
      return Action::Continue;
    std::println(errors, "Failed to read pitch controls.");
    return Action::Error;
  }
  if (size == 0)
    return Action::Stop;
  for (char key : std::span(keys).first(size)) {
    switch (key) {
      case '+':
        shift = std::min(shift + 1, 12);
        break;
      case '-':
        shift = std::max(shift - 1, -12);
        break;
      case '0':
        shift = 0;
        break;
      case 'q':
        return Action::Stop;
    }
  }
  return Action::Continue;
}

/// @brief Check for partial samples before passing any data to the processor.
bool valid_block(std::FILE* input, std::size_t size, std::FILE* errors) {
  if (std::ferror(input)) {
    std::println(errors, "Failed to read audio input.");
    return false;
  }
  if (size % sizeof(float) != 0) {
    std::println(errors, "Incomplete float32 sample at end of input.");
    return false;
  }
  return true;
}
}  // namespace

int process_stream(int semitones, std::FILE* input, std::FILE* output, std::FILE* errors,
                   int controls) {
  PitchShift pitch(48000);
  pitch.set_semitones(semitones);
  std::array<float, 256> block;
  while (true) {
    const auto size = std::fread(block.data(), 1, sizeof(block), input);
    if (!valid_block(input, size, errors))
      return 1;
    if (size == 0)
      return 0;
    if (controls >= 0) {
      const int previous = semitones;
      const auto action = update_pitch(controls, semitones, errors);
      if (action != Action::Continue)
        return action == Action::Stop ? 0 : 1;
      if (semitones != previous) {
        pitch.set_semitones(semitones);
        std::println(errors, "Pitch Shift: {} semitones", semitones);
      }
    }
    pitch.process(block.data(), size / sizeof(float));
    if (std::fwrite(block.data(), 1, size, output) != size || std::fflush(output)) {
      std::println(errors, "Failed to write audio output.");
      return 1;
    }
  }
}

}  // namespace echomancer
