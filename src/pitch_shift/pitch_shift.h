#pragma once

#include <cstddef>
#include <vector>

namespace echomancer {

/// @brief One instance per mono stream. Call all methods on the processing thread.
class PitchShift {
 public:
  /// @param sample_rate Stream rate in Hz, at least 8000.
  explicit PitchShift(unsigned sample_rate);
  /// @brief Set the shift for subsequent blocks, clamped to one octave in either
  /// direction.
  void set_semitones(double semitones);
  /// @brief Process count mono samples in place without allocating.
  void process(float* samples, std::size_t count) noexcept;

 private:
  /// @brief Interpolate the delay line at the given sweep phase.
  float read(double phase) const noexcept;

  std::vector<float> history_;
  std::size_t cursor_ = 0;
  double phase_ = 0;
  double step_ = 0;
  double wet_ = 0;
  double fade_step_;
};

}  // namespace echomancer
