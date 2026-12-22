#include "cli.h"

#include "pitch_shift.h"

#include <boost/program_options.hpp>

#include <array>
#include <print>
#include <sstream>

namespace echomancer {
namespace {
namespace po = boost::program_options;

int process_stream(int semitones, std::FILE* input, std::FILE* output,
                   std::FILE* errors) {
  PitchShift pitch(48000);
  pitch.set_semitones(semitones);
  std::array<float, 256> block;
  while (true) {
    const auto size = std::fread(block.data(), 1, sizeof(block), input);
    if (std::ferror(input)) {
      std::println(errors, "Failed to read audio input.");
      return 1;
    }
    if (size % sizeof(float) != 0) {
      std::println(errors, "Incomplete float32 sample at end of input.");
      return 1;
    }
    if (size == 0) return 0;
    pitch.process(block.data(), size / sizeof(float));
    if (std::fwrite(block.data(), 1, size, output) != size || std::fflush(output)) {
      std::println(errors, "Failed to write audio output.");
      return 1;
    }
  }
}
}  // namespace

int run_cli(const std::vector<std::string>& args, std::FILE* input,
            std::FILE* output, std::FILE* errors) {
  po::options_description options("Options");
  options.add_options()
      ("help", "Show this help")
      ("stream", "Process raw mono 48000 Hz float32 audio from stdin to stdout")
      ("semitones", po::value<int>()->default_value(0), "Pitch Shift from -12 to 12");
  po::positional_options_description positional;
  positional.add("semitones", 1);

  try {
    // Long options only so negative positional shifts remain numeric arguments.
    const auto parsed = po::command_line_parser(args)
        .options(options)
        .positional(positional)
        .style(po::command_line_style::allow_long |
               po::command_line_style::long_allow_next |
               po::command_line_style::long_allow_adjacent)
        .run();
    po::variables_map values;
    po::store(parsed, values);
    po::notify(values);
    if (args.empty() || values.count("help")) {
      std::ostringstream description;
      description << options;
      std::print(output, "Echomancer\nUsage: echomancer --stream [semitones]\n{}",
                 description.str());
      return 0;
    }
    if (!values.count("stream")) throw po::error("Expected --stream");
    const int shift = values["semitones"].as<int>();
    if (shift < -12 || shift > 12) throw po::error("Pitch Shift must be from -12 to 12");
    return process_stream(shift, input, output, errors);
  } catch (const po::error& error) {
    std::println(errors, "{}. Run echomancer --help for usage.", error.what());
    return 2;
  }
}

}  // namespace echomancer
