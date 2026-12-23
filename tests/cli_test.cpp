#include "cli.h"

#include <gtest/gtest.h>
#include <sys/socket.h>
#include <unistd.h>

#include <memory>

#include "stream.h"

namespace {

class CliTest : public testing::Test {
 protected:
  using File = std::unique_ptr<std::FILE, int (*)(std::FILE*)>;
  File input{std::tmpfile(), std::fclose};
  File output{std::tmpfile(), std::fclose};
  File errors{std::tmpfile(), std::fclose};

  void SetUp() override {
    ASSERT_TRUE(input && output && errors);
  }

  int run(const std::vector<std::string>& args) {
    std::rewind(input.get());
    return echomancer::run_cli(args, input.get(), output.get(), errors.get());
  }
};

TEST_F(CliTest, HelpDescribesStream) {
  ASSERT_EQ(run({"--help"}), 0);
  std::rewind(output.get());
  char text[1024]{};
  ASSERT_GT(std::fread(text, 1, sizeof(text) - 1, output.get()), 0u);
  EXPECT_NE(std::string(text).find("--stream"), std::string::npos);
}

TEST_F(CliTest, NeutralPreservesBinarySamplesAndShortFinalBlock) {
  std::vector<float> samples(513, -0.25f);
  samples.back() = 0.75f;
  ASSERT_EQ(std::fwrite(samples.data(), sizeof(float), samples.size(), input.get()),
            samples.size());
  ASSERT_EQ(run({"--stream"}), 0);
  std::rewind(output.get());
  std::vector<float> actual(samples.size());
  ASSERT_EQ(std::fread(actual.data(), sizeof(float), actual.size(), output.get()),
            samples.size());
  EXPECT_EQ(actual, samples);
  EXPECT_EQ(std::fgetc(output.get()), EOF);
}

TEST_F(CliTest, AcceptsSignedPositionalAndNamedShifts) {
  EXPECT_EQ(run({"--stream", "-12"}), 0);
  EXPECT_EQ(run({"--stream", "--semitones=12"}), 0);
}

TEST_F(CliTest, RejectsInvalidArgumentsWithoutAudioOutput) {
  for (auto value : {"-13", "13", "2.5", "abc", "--unknown"}) {
    EXPECT_EQ(run({"--stream", value}), 2) << value;
  }
  EXPECT_EQ(run({"--stream", "--live"}), 2);
  EXPECT_EQ(run({"--live", "-13"}), 2);
  EXPECT_EQ(run({"--semitones", "4"}), 2);
  EXPECT_EQ(run({"--stream", "1", "2"}), 2);
  EXPECT_EQ(std::ftell(output.get()), 0);
  EXPECT_GT(std::ftell(errors.get()), 0);
}

TEST_F(CliTest, RejectsIncompleteSample) {
  std::fputc(1, input.get());
  EXPECT_EQ(run({"--stream"}), 1);
  EXPECT_EQ(std::ftell(output.get()), 0);
}

TEST_F(CliTest, ChangesPitchAndStopsWithinOneStream) {
  // Each datagram simulates a line of terminal input arriving at a block boundary.
  int ends[2];
  ASSERT_EQ(socketpair(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK, 0, ends), 0);
  File reader{fdopen(ends[0], "r"), std::fclose};
  File writer{fdopen(ends[1], "w"), std::fclose};
  ASSERT_TRUE(reader && writer);
  for (const std::string keys : {"++++++++++++++", "0", "---------------", "q"}) {
    ASSERT_EQ(write(ends[1], keys.data(), keys.size()), keys.size());
  }
  std::vector<float> audio(4 * 256, 0.5f);
  ASSERT_EQ(std::fwrite(audio.data(), sizeof(float), audio.size(), input.get()),
            audio.size());
  std::rewind(input.get());
  ASSERT_EQ(
      echomancer::process_stream(0, input.get(), output.get(), errors.get(), ends[0]), 0);
  std::rewind(output.get());
  ASSERT_EQ(std::fread(audio.data(), sizeof(float), audio.size(), output.get()), 3 * 256);
  EXPECT_NE(audio[100], 0.5f);
  EXPECT_EQ(audio[511], 0.5f);
  std::rewind(errors.get());
  char status[256]{};
  ASSERT_GT(std::fread(status, 1, sizeof(status) - 1, errors.get()), 0u);
  EXPECT_STREQ(status,
               "Pitch Shift: 12 semitones\nPitch Shift: 0 semitones\nPitch Shift: -12 "
               "semitones\n");
}

}  // namespace
