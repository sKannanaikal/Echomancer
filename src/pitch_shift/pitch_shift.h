#pragma once

#include <cstddef>
#include <vector>

namespace echomancer {

// One instance per mono stream. Call all methods on the processing thread.
class PitchShift {
 public:
  explicit PitchShift(unsigned sample_rate);
  // Experimental range of one octave in either direction.
  void set_semitones(double semitones);
  void process(float* samples, std::size_t count) noexcept;

 private:
  float read(double phase) const noexcept;

  std::vector<float> history_;
  std::size_t cursor_ = 0;
  double phase_ = 0;
  double step_ = 0;
  double wet_ = 0;
  double fade_step_;
};

}  // namespace echomancer
