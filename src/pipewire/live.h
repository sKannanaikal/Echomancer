#pragma once

#include <cstdio>
#include <functional>
#include <optional>

namespace echomancer {

/// @brief Poll on the main loop for the desired shift or nullopt to stop.
using LiveControl = std::function<std::optional<int>()>;

/// @brief Capture the default microphone and publish Echomancer until interrupted.
/// @return Zero on normal shutdown, one if capture or routing fails.
int run_live(int semitones, std::FILE* errors, const LiveControl& control = {});

}  // namespace echomancer
