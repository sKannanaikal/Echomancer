# Echomancer

Echomancer aims to change the pitch of your Live Voice during Linux calls.
See the [MVP specification](docs/SPEC.md) for the desktop and PipeWire workflow.

## Build and test Echomancer

Use Git, CMake 3.20 or later and a C++23 toolchain with `<print>` support
(tested with GCC 14). The setup script checks out pinned Git submodules
for Boost 1.87.0 and GoogleTest 1.16.0 under `external/`. It fetches only
the nested Boost modules needed for Program_options. Run it after cloning
and whenever dependency revisions change.

```sh
./external/init.sh
cmake -S . -B build
cmake --build build
(cd build && ctest --output-on-failure)
```

CMake exports `build/compile_commands.json` for clangd. Configure with
`-DBUILD_TESTING=OFF` to skip building GoogleTest and the test suite.

## Run the streaming program

Run `build/src/app/echomancer --help` for usage. With no arguments the
program prints help and exits without opening an audio device.

Use headphones for this live monitor example to avoid feedback. It starts
microphone capture through PipeWire, lowers pitch by four semitones and
plays the result through the default output. Press Ctrl+C to stop.

```sh
pw-record --raw --rate 48000 --channels 1 --format f32 - | \
  build/src/app/echomancer --stream -4 | \
  pw-play --raw --rate 48000 --channels 1 --format f32 -
```

The filter reads and writes raw native-endian float32 mono audio at 48 kHz.
Omit the shift for neutral or supply an integer from -12 to 12. The named form
`--stream --semitones=-4` also works. The shift is fixed for this run. Desktop controls and a virtual microphone are pending.

## Pitch Shift library

The processor modifies floating-point samples in place, keeping one output
sample per input sample. Set the Pitch Shift between blocks in semitones.
The experimental range is −12 to +12, with 0 for neutral.

The test uses a 200 Hz tone at 44.1 and 48 kHz. It checks both octave shifts
and a return to neutral in the same stream. The delay sweeps can introduce
audible modulation on speech. Intelligibility and added latency still need
evaluation in a live call.
