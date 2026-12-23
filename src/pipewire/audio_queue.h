#pragma once

#include <array>
#include <span>

namespace echomancer {

/// @brief Bridge different capture and source block sizes on a single PipeWire loop.
/// Keep the newest audio on overflow and supply silence on underrun.
class AudioQueue {
 public:
  static constexpr std::size_t capacity = 4096;

  /// @brief Append processed samples without blocking or allocating.
  void push(std::span<const float> samples) noexcept {
    for (const auto sample : samples) {
      data_[next_] = sample;
      next_ = (next_ + 1) % capacity;
      if (count_ < capacity)
        ++count_;
    }
  }

  /// @brief Fill every requested frame, consuming each queued sample once.
  void fill(std::span<float> output) noexcept {
    for (auto& sample : output) {
      sample = 0;
      if (count_) {
        sample = data_[(next_ + capacity - count_) % capacity];
        --count_;
      }
    }
  }

 private:
  std::array<float, capacity> data_{};
  std::size_t next_ = 0;
  std::size_t count_ = 0;
};

}  // namespace echomancer
