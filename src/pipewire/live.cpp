#include "live.h"

#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>

#include <algorithm>
#include <chrono>
#include <csignal>
#include <memory>
#include <print>

#include "audio_queue.h"
#include "pitch_shift.h"

namespace echomancer {
namespace {
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;
using Stream = std::unique_ptr<pw_stream, decltype(&pw_stream_destroy)>;

/// @brief Both process callbacks run on the same loop, never on realtime threads.
struct Session {
  int shift;
  const LiveControl& control;
  PitchShift pitch{48000};
  AudioQueue audio;
  bool stopped = false;
  bool failed = false;
  Stream capture{nullptr, pw_stream_destroy};
  Stream source{nullptr, pw_stream_destroy};
};

/// @brief Copy borrowed microphone data before applying in-place processing.
void process_input(Session& session, std::span<const float> input) {
  std::array<float, 512> scratch;
  while (!input.empty()) {
    const auto count = std::min(scratch.size(), input.size());
    std::copy_n(input.data(), count, scratch.data());
    session.pitch.process(scratch.data(), count);
    session.audio.push(std::span(scratch).first(count));
    input = input.subspan(count);
  }
}

/// @brief Consume only the populated part of the negotiated mono input buffer.
void capture_audio(void* context) {
  auto& session = *static_cast<Session*>(context);
  auto* stream = session.capture.get();
  auto* buffer = pw_stream_dequeue_buffer(stream);
  if (!buffer)
    return;
  auto& data = buffer->buffer->datas[0];
  auto& chunk = *data.chunk;
  if (!data.data || chunk.offset > data.maxsize ||
      chunk.size > data.maxsize - chunk.offset || chunk.offset % sizeof(float) ||
      chunk.size % sizeof(float)) {
    session.failed = true;
  } else if (session.source && pw_stream_get_state(session.source.get(), nullptr) ==
                                   PW_STREAM_STATE_STREAMING) {
    auto* start = static_cast<float*>(data.data) + chunk.offset / sizeof(float);
    std::span samples(start, chunk.size / sizeof(float));
    process_input(session, samples);
  }
  if (pw_stream_queue_buffer(stream, buffer) < 0)
    session.failed = true;
}

/// @brief Supply a mono block sized to the downstream graph's request.
void publish_audio(void* context) {
  auto& session = *static_cast<Session*>(context);
  auto* stream = session.source.get();
  auto* buffer = pw_stream_dequeue_buffer(stream);
  if (!buffer)
    return;
  auto& data = buffer->buffer->datas[0];
  const auto capacity = data.maxsize / sizeof(float);
  const auto frames =
      buffer->requested ? std::min<std::size_t>(capacity, buffer->requested) : capacity;
  if (data.data) {
    session.audio.fill({static_cast<float*>(data.data), frames});
    data.chunk->offset = 0;
    data.chunk->stride = sizeof(float);
    data.chunk->size = frames * sizeof(float);
    buffer->size = frames;
  } else {
    session.failed = true;
  }
  if (pw_stream_queue_buffer(stream, buffer) < 0)
    session.failed = true;
}

/// @brief Select the default input before exposing our own virtual source.
bool connect_stream(Session& session, pw_loop* loop, bool capture) {
  static const pw_stream_events input_events{.version = PW_VERSION_STREAM_EVENTS,
                                             .process = capture_audio};
  static const pw_stream_events output_events{.version = PW_VERSION_STREAM_EVENTS,
                                              .process = publish_audio};
  auto* props =
      capture
          ? pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CATEGORY,
                              "Capture", PW_KEY_NODE_NAME, "echomancer.capture", nullptr)
          : pw_properties_new(PW_KEY_MEDIA_CLASS, "Audio/Source", PW_KEY_NODE_VIRTUAL,
                              "true", PW_KEY_NODE_NAME, "echomancer.source",
                              PW_KEY_NODE_DESCRIPTION, "Echomancer",
                              PW_KEY_PRIORITY_SESSION, "1", nullptr);
  auto& stream = capture ? session.capture : session.source;
  stream.reset(pw_stream_new_simple(loop, "Echomancer", props,
                                    capture ? &input_events : &output_events, &session));
  if (!stream)
    return false;
  spa_audio_info_raw info{.format = SPA_AUDIO_FORMAT_F32,
                          .rate = 48000,
                          .channels = 1,
                          .position = {SPA_AUDIO_CHANNEL_MONO}};
  alignas(8) std::array<unsigned char, 512> storage{};
  spa_pod_builder builder = SPA_POD_BUILDER_INIT(storage.data(), storage.size());
  const spa_pod* format =
      spa_format_audio_raw_build(&builder, SPA_PARAM_EnumFormat, &info);
  const auto flags = PW_STREAM_FLAG_MAP_BUFFERS | PW_STREAM_FLAG_DONT_RECONNECT |
                     (capture ? PW_STREAM_FLAG_AUTOCONNECT : 0);
  return pw_stream_connect(stream.get(),
                           capture ? PW_DIRECTION_INPUT : PW_DIRECTION_OUTPUT, PW_ID_ANY,
                           static_cast<pw_stream_flags>(flags), &format, 1) >= 0;
}

/// @brief Apply changes between process callbacks without resetting the delay line.
bool poll_controls(Session& session, std::FILE* errors) {
  if (!session.control)
    return true;
  const auto shift = session.control();
  if (!shift)
    return false;
  if (*shift != session.shift) {
    session.shift = *shift;
    session.pitch.set_semitones(*shift);
    std::println(errors, "Pitch Shift: {} semitones", *shift);
  }
  return true;
}

/// @brief Drop buffered audio when the downstream listener stops.
void update_delivery(Session& session, bool delivering, std::FILE* errors) {
  std::println(errors, "{}", delivering ? "Live Voice active." : "Live Voice inactive.");
  if (!delivering) {
    session.audio = {};
    session.pitch = PitchShift(48000);
    session.pitch.set_semitones(session.shift);
  }
}

/// @brief Report capture separately from active delivery to a listener.
int serve(Session& session, pw_loop* loop, std::FILE* errors) {
  auto deadline = Clock::now() + 5s;
  bool active = false;
  while (!session.stopped && poll_controls(session, errors)) {
    const int result = pw_loop_iterate(loop, 100);
    if ((result < 0 && result != -EINTR) || session.failed)
      return 1;
    const auto input = pw_stream_get_state(session.capture.get(), nullptr);
    if (input <= PW_STREAM_STATE_UNCONNECTED)
      return 1;
    if (!session.source && input == PW_STREAM_STATE_STREAMING) {
      if (!connect_stream(session, loop, false))
        return 1;
      std::println(errors, "Capturing microphone. Select Echomancer in your call app.");
      deadline = Clock::now() + 5s;
    }
    const auto output = session.source
                            ? pw_stream_get_state(session.source.get(), nullptr)
                            : PW_STREAM_STATE_CONNECTING;
    if (output <= PW_STREAM_STATE_UNCONNECTED)
      return 1;
    if (input == PW_STREAM_STATE_STREAMING && output >= PW_STREAM_STATE_PAUSED)
      deadline = Clock::now() + 5s;
    if (Clock::now() >= deadline)
      return 1;
    const bool delivering =
        input == PW_STREAM_STATE_STREAMING && output == PW_STREAM_STATE_STREAMING;
    if (active != delivering) {
      active = delivering;
      update_delivery(session, active, errors);
    }
  }
  return 0;
}

/// @brief Release both streams before destroying their owning loop.
int start(int shift, std::FILE* errors, const LiveControl& control) {
  std::unique_ptr<pw_main_loop, decltype(&pw_main_loop_destroy)> main_loop(
      pw_main_loop_new(nullptr), pw_main_loop_destroy);
  if (!main_loop)
    return 1;
  auto* loop = pw_main_loop_get_loop(main_loop.get());
  Session session{shift, control};
  session.pitch.set_semitones(shift);
  const auto stop = [](void* context, int) {
    static_cast<Session*>(context)->stopped = true;
  };
  if (!pw_loop_add_signal(loop, SIGINT, stop, &session) ||
      !pw_loop_add_signal(loop, SIGTERM, stop, &session))
    return 1;
  pw_loop_enter(loop);
  const int status =
      connect_stream(session, loop, true) ? serve(session, loop, errors) : 1;
  pw_loop_leave(loop);
  return status;
}
}  // namespace

int run_live(int semitones, std::FILE* errors, const LiveControl& control) {
  pw_init(nullptr, nullptr);
  const int result = start(semitones, errors, control);
  pw_deinit();
  if (result)
    std::println(
        errors,
        "PipeWire capture or routing failed. Check the server and default microphone.");
  return result;
}
}  // namespace echomancer
