# Feedback on Stack

For possible security vulnerabilities, follow the [security policy](SECURITY.md) to report them privately.

I’m building Stack to learn real-time audio and networking. I welcome bug reports and written suggestions from people trying it with friends. Please use GitHub Issues for feedback and describe the change you’d like to see.

## Reporting a problem

Search [existing issues](https://github.com/HuyN2105/Stack-RTC/issues) first. If someone has reported the same problem, add any new details there. Otherwise, [open an issue](https://github.com/HuyN2105/Stack-RTC/issues/new/choose).

- **Bug reports.** Tell me what you tried, what happened, and what you expected. For call problems, mention who could hear whom and whether you used one PC or several.
- **Feature ideas.** Describe what you wanted to do and where you got stuck. A short example from a real call helps.

Issues are public. Remove passwords, addresses and personal details from screenshots or logs. Use names like P1 and P2 and leave out recordings of other people.

## Local setup

You can report a problem with the executable you already have. If you want to reproduce a problem from source, follow the [Windows installation guide](README.md#installation) for MSYS2 or use a 64-bit MinGW toolchain with Ninja and CMake 4.3 or newer. The repository includes the Opus and PortAudio libraries.

From the repository root, run the following commands to identify the build and check the project.

```powershell
git rev-parse --short HEAD
cmake --version
g++ --version
cmake --workflow --preset check
```

If the build stops, include the command you ran, the first error and a few lines around it. Mention which terminal you used. Different terminals can pick up different copies of CMake or MinGW on the same machine.

## Testing a call

You can run the tests on one PC without a microphone. The first command below repeats the whole suite after the preset build. The second shows what each participant received during the group call test.

```powershell
ctest --preset windows
ctest --preset windows -R stack_group_call_tests -V
```

For a live call, describe the sequence of events from one listener’s point of view. For example, “P1 hosted and joined locally. P2 and P3 joined from separate PCs. P3 heard both voices until P2 left, then P1 went silent for two seconds.” Include how often it happened and what restored the sound.

If the automated test passes and a live call still sounds wrong, mention the input and output devices and whether several clients shared a headset. The automated test reads audio directly from the playback queues. Device settings and network conditions can help explain differences between that result and a live call.

## Code style and pull requests

Stack is a personal project. I handle implementation myself and accept feedback through issues. Please describe proposed changes in words and leave out patches and pull requests. The [license](LICENSE) explains when written permission is required.

When referring to code, include the file, function and commit so I can find the relevant lines. Stack uses four-space indentation and attached braces. The optional [clang-format configuration](.clang-format) covers the project’s own C++ files. For a formatting preview, run `clang-format src/audio/audio_mixer.cpp` to print the result in your terminal.

Please follow the [code of conduct](CODE_OF_CONDUCT.md). I review feedback as time allows.
