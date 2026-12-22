#include "pitch_shift.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace echomancer {

PitchShift::PitchShift(unsigned sample_rate)
    : history_(sample_rate / 25 + 2), fade_step_(200.0 / std::max(1u, sample_rate)) {
  if (sample_rate < 8000)
    throw std::invalid_argument("Expected at least 8000 Hz");
}

void PitchShift::set_semitones(double semitones) {
  if (!std::isfinite(semitones))
    throw std::invalid_argument("Invalid Pitch Shift");
  const double ratio = std::exp2(std::clamp(semitones, -12.0, 12.0) / 12);
  // Increasing delay slows the read head, lowering pitch.
  step_ = (1 - ratio) / (history_.size() - 2);
}

float PitchShift::read(double phase) const noexcept {
  const double delay = phase * (history_.size() - 2);
  const auto whole = static_cast<std::size_t>(delay);
  const auto newer = (cursor_ + history_.size() - whole) % history_.size();
  const auto older = newer == 0 ? history_.size() - 1 : newer - 1;
  return history_[newer] + (history_[older] - history_[newer]) * (delay - whole);
}

void PitchShift::process(float* samples, std::size_t count) noexcept {
  for (std::size_t i = 0; i < count; ++i) {
    history_[cursor_] = samples[i];
    // Fade to direct audio over 5 ms when returning to neutral.
    wet_ = std::clamp(wet_ + (step_ == 0 ? -fade_step_ : fade_step_), 0.0, 1.0);
    if (wet_ > 0) {
      // Two overlapping 40 ms delay sweeps. Each head wraps at zero gain.
      const double other = phase_ < 0.5 ? phase_ + 0.5 : phase_ - 0.5;
      const double weight = 1 - std::abs(2 * phase_ - 1);
      const double shifted = weight * read(phase_) + (1 - weight) * read(other);
      samples[i] += wet_ * (shifted - samples[i]);
      phase_ += step_;
      phase_ -= std::floor(phase_);
    }
    cursor_ = (cursor_ + 1) % history_.size();
  }
}

}  // namespace echomancer
