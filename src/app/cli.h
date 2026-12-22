#pragma once

#include <cstdio>
#include <string>
#include <vector>

namespace echomancer {

/// @brief Run the CLI with borrowed audio and diagnostic streams.
/// @return 0 on success, 1 on I/O failure or 2 for invalid arguments.
int run_cli(const std::vector<std::string>& args, std::FILE* input, std::FILE* output,
            std::FILE* errors);

}  // namespace echomancer
