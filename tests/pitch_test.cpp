#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

#include "pitch_shift.h"

class PitchShiftTest : public testing::TestWithParam<unsigned> {};

TEST_P(PitchShiftTest, ShiftsOctavesAndReturnsToNeutral) {
  const unsigned rate = GetParam();
  echomancer::PitchShift processor(rate);
  std::vector<float> tone(2 * rate);
  for (unsigned i = 0; i < tone.size(); ++i)
    tone[i] = std::sin(2 * std::numbers::pi * 200 * i / rate);

  for (int shift : {0, -12, 12, 0}) {
    SCOPED_TRACE(shift);
    processor.set_semitones(shift);
    auto audio = tone;
    for (std::size_t i = 0; i < audio.size(); i += 127)
      processor.process(audio.data() + i, std::min<std::size_t>(127, audio.size() - i));

    // Count rising zero crossings over the final second after settling.
    int hz = 0;
    for (unsigned i = 0; i < audio.size(); ++i) {
      ASSERT_TRUE(std::isfinite(audio[i])) << i;
      ASSERT_LE(std::abs(audio[i]), 1.001) << i;
      if (shift == 0 && i >= rate) {
        ASSERT_EQ(audio[i], tone[i]) << i;
      }
      if (i >= rate && audio[i - 1] <= 0 && audio[i] > 0)
        ++hz;
    }
    const int expected = shift == 0 ? 200 : shift < 0 ? 100 : 400;
    EXPECT_NEAR(hz, expected, 1);
  }
}

INSTANTIATE_TEST_SUITE_P(SampleRates, PitchShiftTest, testing::Values(44100u, 48000u));
