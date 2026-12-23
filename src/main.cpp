#include "cli.h"

//Test

/// @brief Connect the command-line application to the standard streams.
int main(int argc, char** argv) {
  return echomancer::run_cli({argv + 1, argv + argc}, stdin, stdout, stderr);
}
