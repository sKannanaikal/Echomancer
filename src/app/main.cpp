#include "cli.h"

int main(int argc, char** argv) {
  return echomancer::run_cli({argv + 1, argv + argc}, stdin, stdout, stderr);
}
