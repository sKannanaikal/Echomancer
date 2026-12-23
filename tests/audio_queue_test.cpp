#include "audio_queue.h"

#include <gtest/gtest.h>

#include <numeric>

namespace {
TEST(AudioQueueTest, PreservesOrderAcrossBlocksAndZeroFillsUnderrun) {
  echomancer::AudioQueue queue;
  queue.push(std::array{1.f, 2.f, 3.f});
  std::array<float, 2> first{};
  queue.fill(first);
  EXPECT_EQ(first, (std::array{1.f, 2.f}));
  queue.push(std::array{4.f});
  std::array<float, 4> next{9, 9, 9, 9};
  queue.fill(next);
  EXPECT_EQ(next, (std::array{3.f, 4.f, 0.f, 0.f}));
}

TEST(AudioQueueTest, KeepsMostRecentAudioAfterOverflow) {
  echomancer::AudioQueue queue;
  std::array<float, queue.capacity + 17> input;
  std::iota(input.begin(), input.end(), 0.f);
  queue.push(input);
  std::array<float, queue.capacity> output;
  queue.fill(output);
  EXPECT_TRUE(std::equal(output.begin(), output.end(), input.begin() + 17));
}
}  // namespace
