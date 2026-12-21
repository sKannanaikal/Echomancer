# Echomancer MVP specification

## Problem Statement

I want to raise or lower the pitch of my voice during a call on Linux. I need the people on the call to hear the change while I speak, and I want the processing to stay on my computer without creating a recording.

## Solution

Echomancer is a C++ desktop application for Linux with PipeWire. It captures the system's default microphone when the user clicks Start, applies a live pitch shift, and sends the result to a virtual microphone named **Echomancer**. The user selects that microphone in their call app. A single slider adjusts pitch in either direction, with a neutral center. The window shows whether capture is active.

## User Stories

1. As a Linux user, I want to start live processing from a small desktop window, so that I can set up before joining a call.
2. As a caller, I want Echomancer to use my default microphone, so that I can use the microphone I've already configured.
3. As a caller, I want to select Echomancer in my call app's microphone settings, so that the other participants hear my processed voice.
4. As a caller, I want to move the slider left to lower my pitch and right to raise it, so that I can change how my voice sounds during the call.
5. As a caller, I want to return the slider to its neutral position, so that I can speak at my original pitch through the same virtual microphone.
6. As a caller, I want pitch adjustments to take effect while I speak, so that I can adjust my voice without restarting the session.
7. As a caller, I want speech to stay intelligible and keep its pace, so that I can hold a normal conversation.
8. As a user, I want to see when capture is active, so that I can tell whether Echomancer is using my microphone.
9. As a user, I want Stop and exit to release the microphone, so that I control when Echomancer captures audio.
10. As a user, I want processing to happen on my computer without saving audio, so that using Echomancer creates no recording.
11. As a user, I want to see an error if capture or routing cannot start, so that I can tell when the processed output is unavailable.

## Implementation Decisions

- Use C++ and target Linux systems running PipeWire. Keep the pitch processor independent of Linux audio routing so Windows, IOS, AndroidOS and macOS implementations can reuse it later.
- Expose a named PipeWire virtual microphone. Let the user select it in the call app and leave system default device settings alone.
- Use the default microphone selected by the system when the user clicks Start. Opening the app starts in the stopped state, with the pitch slider at neutral.
- Shift pitch without changing speaking speed. Apply slider changes during a live session, including a return to neutral.
- Show an active state only when capture and processed output are running. On Stop or exit, end capture and stop feeding audio to the virtual microphone. If startup fails, show an error and release any audio resources already acquired.
- Process audio locally and keep only the temporary buffers needed for live processing. Echomancer creates no audio files and sends no audio to a processing service. The call app handles transmission to remote participants.

## Testing Decisions

- Use the desktop controls and the downstream call as the primary acceptance test. With the virtual microphone selected, a remote listener must hear neutral, lowered, raised, and neutral pitch again in one call as the caller moves the slider. Speech must remain intelligible, and the delay must allow normal conversational turn-taking.
- Verify the session lifecycle through the same workflow. On launch, capture is inactive. Start uses the system default microphone and shows active status. Stop and exit end capture and the processed feed. A missing input or routing failure leaves the app inactive and displays an error.
- Exercise the pitch processor through its audio input and output using a deterministic signal. Check that neutral preserves pitch, shifts move the measured pitch in the expected direction, and sustained processing preserves stream duration. This gives a repeatable check alongside the listening test.
- Verify that the live workflow creates no audio files and requires no network connection for processing. Use a local consumer of the virtual microphone for the offline check.
- The starter repository has no existing test suite or audio test utilities.

## Out of Scope

- Editing existing recordings or recording and exporting new audio. Recording in a future release will require explicit user action.
- Premade voices and effects beyond pitch shifting.
- Windows and macOS support, integrations specific to individual call apps, and validation across multiple call apps in the MVP.
- A microphone picker and automatic switching of the call app's microphone setting.

## Further Notes

- The reference call app is open. One successful call on the target Linux setup is sufficient for MVP acceptance.
- Choose the slider range and pitch-shifting algorithm during implementation. The MVP uses the live call test to judge latency and speech quality. Record measured added latency when validating the implementation.
