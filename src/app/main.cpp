#include "pitch_shift.h"

#include <array>
#include <charconv>
#include <iostream>
#include <string_view>

namespace {

constexpr auto usage =
    "Echomancer\n"
    "Usage: echomancer --stream [semitones]\n"
    "Read raw mono 48000 Hz float32 samples from stdin and write to stdout.\n"
    "Pitch Shift is an integer from -12 to 12 (default 0).\n";

int process_stream(int semitones) {
  echomancer::PitchShift pitch(48000);
  pitch.set_semitones(semitones);
  std::array<float, 256> block;
  auto* bytes = reinterpret_cast<char*>(block.data());
  while (true) {
    std::cin.read(bytes, sizeof(block));
    const auto size = std::cin.gcount();
    if (std::cin.bad() || (std::cin.fail() && !std::cin.eof())) {
      std::cerr << "Failed to read audio input.\n";
      return 1;
    }
    if (size % sizeof(float) != 0) {
      std::cerr << "Incomplete float32 sample at end of input.\n";
      return 1;
    }
    if (size == 0) return 0;
    pitch.process(block.data(), size / sizeof(float));
    if (!std::cout.write(bytes, size).flush()) {
      std::cerr << "Failed to write audio output.\n";
      return 1;
    }
    if (std::cin.eof()) return 0;
  }
}

}  // namespace

int main(int argc, char** argv) {
  if (argc == 1 || (argc == 2 && std::string_view(argv[1]) == "--help")) {
    std::cout << usage;
    return 0;
  }
  if (argc > 3 || std::string_view(argv[1]) != "--stream") {
    std::cerr << usage;
    return 2;
  }
  int semitones = 0;
  if (argc == 3) {
    const std::string_view value(argv[2]);
    const auto end = value.data() + value.size();
    const auto result = std::from_chars(value.data(), end, semitones);
    if (result.ec != std::errc{} || result.ptr != end ||
        semitones < -12 || semitones > 12) {
      std::cerr << usage;
      return 2;
    }
  }
  return process_stream(semitones);
}
