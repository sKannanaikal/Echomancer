#pragma once

#include <cstdio>
#include <string>
#include <vector>

namespace echomancer {

int run_cli(const std::vector<std::string>& args, std::FILE* input,
            std::FILE* output, std::FILE* errors);

}  // namespace echomancer
