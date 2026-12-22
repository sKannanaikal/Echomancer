#include "pitch_shift.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

int main() {
  for (unsigned rate : {44100u, 48000u}) {
    echomancer::PitchShift processor(rate);
    std::vector<float> tone(2 * rate);
    for (unsigned i = 0; i < tone.size(); ++i)
      tone[i] = std::sin(2 * std::acos(-1.0) * 200 * i / rate);

    for (int shift : {0, -12, 12, 0}) {
      processor.set_semitones(shift);
      auto audio = tone;
      for (std::size_t i = 0; i < audio.size(); i += 127)
        processor.process(audio.data() + i, std::min<std::size_t>(127, audio.size() - i));

      // Count rising zero crossings over the final second after settling.
      int hz = 0;
      for (unsigned i = 0; i < audio.size(); ++i) {
        if (!std::isfinite(audio[i]) || std::abs(audio[i]) > 1.001 ||
            (shift == 0 && i >= rate && audio[i] != tone[i])) {
          std::cerr << "Invalid output at sample " << i << " for shift " << shift << '\n';
          return 1;
        }
        if (i >= rate && audio[i-1] <= 0 && audio[i] > 0) ++hz;
      }
      const int expected = shift == 0 ? 200 : shift < 0 ? 100 : 400;
      if (std::abs(hz - expected) > 1) {
        std::cerr << "Expected " << expected << " Hz, measured " << hz << " Hz\n";
        return 1;
      }
    }
  }
}
