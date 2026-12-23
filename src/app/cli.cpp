#include "cli.h"

#include <fcntl.h>
#include <unistd.h>

#include <boost/program_options.hpp>
#include <print>
#include <sstream>

#include "live.h"
#include "stream.h"

namespace echomancer {
namespace {
namespace po = boost::program_options;

/// @brief Keep terminal commands separate from binary stdin and stdout.
int interactive_stream(bool live, int shift, std::FILE* input, std::FILE* output,
                       std::FILE* errors) {
  const int fd = ::open("/dev/tty", O_RDONLY | O_NONBLOCK | O_CLOEXEC);
  if (fd < 0) {
    std::println(errors, "Interactive mode requires a controlling terminal.");
    return 1;
  }
  std::println(
      errors,
      "Pitch Shift: {} semitones. Type +, -, 0 (neutral) or q (stop), then Enter.",
      shift);
  Action action = Action::Continue;
  const auto poll = [&]() -> std::optional<int> {
    action = update_pitch(fd, shift, errors);
    if (action != Action::Continue)
      return std::nullopt;
    return shift;
  };
  const int result = live ? run_live(shift, errors, poll)
                          : process_stream(shift, input, output, errors, fd);
  ::close(fd);
  return action == Action::Error ? 1 : result;
}

/// @brief Allow negative positional shifts by accepting only long option names.
po::variables_map parse_options(const std::vector<std::string>& args,
                                const po::options_description& options) {
  po::positional_options_description positional;
  positional.add("semitones", 1);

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
  return values;
}
}  // namespace

int run_cli(const std::vector<std::string>& args, std::FILE* input, std::FILE* output,
            std::FILE* errors) {
  po::options_description options("Options");
  options.add_options()("help", "Show this help")(
      "live", "Capture the default microphone and publish Echomancer")(
      "stream", "Process raw mono 48000 Hz float32 audio from stdin to stdout")(
      "interactive", "Adjust pitch using terminal commands during streaming")(
      "semitones", po::value<int>()->default_value(0), "Pitch Shift from -12 to 12");
  try {
    const auto values = parse_options(args, options);
    if (args.empty() || values.count("help")) {
      std::ostringstream description;
      description << options;
      std::print(output,
                 "Echomancer\nUsage: echomancer (--stream | --live) [semitones] "
                 "[--interactive]\n{}",
                 description.str());
      return 0;
    }
    if (values.count("live") == values.count("stream"))
      throw po::error("Choose exactly one of --stream or --live");
    const int shift = values["semitones"].as<int>();
    if (shift < -12 || shift > 12)
      throw po::error("Pitch Shift must be from -12 to 12");
    const bool live = values.count("live");
    if (values.count("interactive"))
      return interactive_stream(live, shift, input, output, errors);
    if (live)
      return run_live(shift, errors);
    return process_stream(shift, input, output, errors);
  } catch (const po::error& error) {
    std::println(errors, "{}. Run echomancer --help for usage.", error.what());
    return 2;
  }
}

}  // namespace echomancer
