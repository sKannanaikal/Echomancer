# Echomancer

Echomancer aims to change the pitch of your Live Voice during Linux calls.
See the [MVP specification](docs/SPEC.md) for the desktop and PipeWire workflow.

## Build and test the Pitch Shift processor

Use CMake 3.16 or later and a C++17 compiler.

```sh
cmake -S . -B build
cmake --build build
(cd build && ctest --output-on-failure)
```

The current build provides a mono audio library and a signal test. Desktop
controls, microphone capture and virtual microphone routing are still pending.

The processor modifies floating-point samples in place, keeping one output
sample per input sample. Set the Pitch Shift between blocks in semitones.
The experimental range is −12 to +12, with 0 for neutral.

The test uses a 200 Hz tone at 44.1 and 48 kHz. It checks both octave shifts
and a return to neutral in the same stream. The delay sweeps can introduce
audible modulation on speech. Intelligibility and added latency still need
evaluation in a live call.
