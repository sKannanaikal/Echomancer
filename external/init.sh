#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
git submodule update --init --depth 1 external/boost external/googletest

# Boost 1.87 Program_options and its transitive CMake dependencies.
git -C external/boost submodule update --init --depth 1 --jobs 6 tools/cmake \
  libs/any libs/assert libs/bind libs/concept_check libs/config libs/container \
  libs/container_hash libs/core libs/describe libs/detail libs/function \
  libs/function_types libs/functional libs/fusion libs/intrusive libs/io \
  libs/iterator libs/lexical_cast libs/move libs/mp11 libs/mpl libs/optional \
  libs/predef libs/preprocessor libs/program_options libs/smart_ptr \
  libs/static_assert libs/throw_exception libs/tokenizer libs/tuple \
  libs/type_index libs/type_traits libs/typeof libs/utility
