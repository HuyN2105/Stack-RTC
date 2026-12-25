# Stack

![Stack — account-free LAN voice chat](docs/stack-social-preview.png)

[![Windows build and tests](https://github.com/HuyN2105/Stack-RTC/actions/workflows/windows.yml/badge.svg?branch=main)](https://github.com/HuyN2105/Stack-RTC/actions/workflows/windows.yml)

[Install and build](#installation) · [Run a call](#run-a-call) · [Watch the group call demo](docs/group-call-demo.gif) · [Roadmap](#roadmap)

## Why I started Stack

My friends and I often go to internet cafés to play games together. It can be hard to get enough PCs next to each other, and even when we do, the café is usually too loud to talk over the game. Voice chat helps, but some of my friends don't have Discord accounts, and creating an account or signing in on a shared PC adds friction when we just want to start playing.

I started Stack to make it easier for us to get into a group call. It's also how I'm learning digital signal processing (DSP) through a project I want to use. I want to understand how microphone samples become something you can send over a network, how to mix several voices, and how to keep playback smooth when audio arrives late.

## Project description

Stack is an account-free voice chat app for friends playing on the same local network. The Windows prototype supports group calls with overlapping voices. One friend starts a room, and the others join using the host’s LAN address and a display name. The host can also join from a second terminal.

### How a LAN call works

The prototype already relays live voice over LAN. This flow follows one speaker’s audio from P1’s microphone to P2’s headphones. The same path runs in the opposite direction when P2 talks.

```mermaid
flowchart LR
    send("<b>P1 · Capture</b><br/>PortAudio → PCM queue<br/>Encode 20 ms with Opus")
    relay("<b>Room host · Relay</b><br/>Attach the speaker ID<br/>Forward to other clients")
    play("<b>P2 · Playback</b><br/>Decode P1’s Opus stream<br/>Mix voices → PortAudio")

    send -->|UDP| relay -->|UDP| play

    classDef audio fill:#123632,stroke:#66e2b4,color:#effff8,stroke-width:2px
    classDef network fill:#182942,stroke:#8baef5,color:#f0f5ff,stroke-width:2px
    class send,play audio
    class relay network
    linkStyle default stroke:#7c93ad,stroke-width:2px
```

The host confirms each join before the client sends voice. It tracks clients through heartbeats and reuses participant IDs when someone leaves or times out. When forwarding audio, it preserves the sender’s sequence number and skips the sender. Playback waits for two mixed blocks (40 ms) at startup or after the queue runs dry.

#### How overlapping voices reach one listener

When P1 and P2 talk together, P3 decodes each stream separately and queues up to three blocks per speaker. Every 20 ms, P3 takes one block from each speaker who has audio ready and sums the samples into one stereo block. If P2’s queue is empty, P1 can keep playing.

```mermaid
flowchart LR
    p1(["P1 speaks"]) --> relay("<b>Room host</b><br/>Relay each Opus stream")
    p2(["P2 speaks"]) --> relay

    subgraph listener ["P3 · Listening client"]
        s1("<b>P1 stream</b><br/>Opus decode → PCM queue") --> mix
        s2("<b>P2 stream</b><br/>Opus decode → PCM queue") --> mix
        mix("<b>Mix and play</b><br/>Sum the decoded PCM<br/>One 20 ms stereo block")
    end

    relay --> s1
    relay --> s2

    classDef first fill:#123632,stroke:#66e2b4,color:#effff8
    classDef second fill:#282342,stroke:#bcabff,color:#f7f2ff
    classDef network fill:#182942,stroke:#8baef5,color:#f0f5ff
    classDef output fill:#123632,stroke:#66e2b4,color:#effff8,stroke-width:2px
    class p1,s1 first
    class p2,s2 second
    class relay network
    class mix output
    style listener fill:#10192a,stroke:#526685,color:#e2eafe
    linkStyle default stroke:#7c93ad,stroke-width:2px
```

At 48 kHz, each block holds 960 stereo frames. If the mix peaks above 0.95, Stack scales the whole block down to preserve the balance between channels. The client currently decodes packets in arrival order. The next step is to handle late, missing and reordered packets separately for each speaker.

## Installation

Stack builds on 64-bit Windows with CMake 4.3 or newer, Ninja and MinGW-w64. The repository includes the headers, static libraries and license notices for [Opus 1.6.1](third_party/opus) and [PortAudio 19.7.0-devel](third_party/portaudio). Stack uses the default Windows audio devices and needs no account or environment file.

### Install the build tools

If you already have CMake, Ninja, GCC and `windres` on your `PATH`, skip to the build step. Otherwise, install [MSYS2](https://www.msys2.org/), open **MSYS2 UCRT64** and run the following commands. If an update closes the terminal, reopen UCRT64 and repeat the update before installing packages.

```bash
pacman -Syu
pacman -S --needed git mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

### Build and test

From UCRT64 or a PowerShell session with the tools on `PATH`, clone the repository and run the same [CMake workflow](CMakePresets.json) used in CI.

```powershell
git clone https://github.com/HuyN2105/Stack-RTC.git
cd Stack-RTC
cmake --workflow --preset check
```

This builds `build/windows/Stack_RTC.exe` and runs all six tests. Keep the MinGW runtime on `PATH` when running the executable. In PowerShell with MSYS2 installed in its default location, use `$env:Path = "C:\msys64\ucrt64\bin;$env:Path"`.

<details>
<summary>Manual build with Ninja or an existing CLion toolchain</summary>

```powershell
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

This layout puts the executable in `build/`. Use `build/` in place of `build/windows/` in the examples below.

</details>

## Run a call

From the repository root, start the room in one terminal and join it from another. The relay uses UDP port `43872` by default, and `join` uses the default Windows microphone and output device.

```sh
# Host terminal
./build/windows/Stack_RTC.exe host

# Client terminal on the hosting PC
./build/windows/Stack_RTC.exe join 127.0.0.1 "P1"

# Client terminal on another PC, using the host's LAN IPv4 address
./build/windows/Stack_RTC.exe join 192.168.1.50 "P2"

# Optional third player on another PC
./build/windows/Stack_RTC.exe join 192.168.1.50 "P3"
```

Replace `192.168.1.50` with the host’s address. Wait for the join confirmation, then press Enter when you want to leave. The local `audio` test uses fixed device indices. Check the input and output indices in [main.cpp](src/main.cpp) before running `./build/windows/Stack_RTC.exe audio`.

**Testing on one PC?** Two clients sharing the same mic and headphones can play two slightly delayed copies of your voice. This can sound metallic because the copies reinforce some frequencies and cancel others. For a listening test, keep only one client’s output audible if Windows lets you mute the other separately. For a three-person test without shared devices, use the command below.

## Tests

Run the suite again from the repository root after building with the preset.

```powershell
ctest --preset windows
```

The six tests cover packet parsing, audio queues, the mixer, an Opus round trip, the UDP relay and a three-client call. They run without an audio device or a second PC.

### Group call demo

This silent replay shows selected output from a real [three-client test](tests/group_call_tests.cpp). Each client sends a distinct tone. P3 receives both other tones in the same block, then continues to receive P1 after P2 leaves.

![Three clients join, exchange audio and continue the call after P2 leaves](docs/group-call-demo.gif)

To reproduce the demo locally, run the group call test with verbose output.

```powershell
ctest --preset windows -R stack_group_call_tests -V
```

The test uses the UDP relay, Opus and the mixer on localhost. It checks the playback queues for overlapping voices and self-echo. Each check drains all available blocks, so a block queued near a timing boundary can bring the count to 51 in 50 intervals.

## Repository layout

- `src/` contains the application entry point and implementation files.
- `include/` contains project headers. Audio and networking code use matching `audio/` and `net/` subdirectories under `src/` and `include/`.
- `tests/` contains the CTest targets, including the three-client demo.
- `third_party/` contains the Opus and PortAudio headers and static libraries used by CMake.
- `docs/` contains artwork and other documentation assets.

The `build/` directory and the dependency source trees under `external_files/` are local to each checkout.

## Roadmap

```mermaid
flowchart TB
    subgraph lan ["Windows LAN alpha"]
        direction LR
        prototype("<b>Done · LAN voice</b><br/>Stereo audio and UDP")
        groupCall("<b>Done · Three-person calls</b><br/>Mix overlapping voices")
        jitter("<b>Next · Jitter buffers</b><br/>Handle late and lost packets")
        rooms("<b>Host and join</b><br/>Find rooms on the LAN")
        desktop("<b>Desktop app</b><br/>Lobby and call controls")
        release("<b>Test the alpha</b><br/>Play a café match")
        prototype --> groupCall --> jitter --> rooms --> desktop --> release
    end

    subgraph expansion ["After the alpha"]
        direction LR
        frontend("<b>Desktop UI and UX</b><br/>Refine screens and add controls")
        spatial("<b>Spatial rooms</b><br/>Seat-based audio")
        tools("<b>Audio tools</b><br/>EQ and soundcheck")
        browser("<b>Browser calls</b><br/>WebRTC guest invites")
        frontend --> spatial --> tools --> browser
    end

    lan --> expansion

    classDef shipped fill:#123632,stroke:#66e2b4,color:#effff8,stroke-width:2px
    classDef nextUp fill:#3c2b14,stroke:#ffbf69,color:#fff4df,stroke-width:2px
    classDef later fill:#182942,stroke:#8baef5,color:#f0f5ff
    class prototype,groupCall shipped
    class jitter nextUp
    class rooms,desktop,release,frontend,spatial,tools,browser later
    style lan fill:#10192a,stroke:#526685,color:#e2eafe
    style expansion fill:#10192a,stroke:#526685,color:#e2eafe
    linkStyle default stroke:#7c93ad,stroke-width:2px
```

### First release · Windows LAN alpha

The goal is for three friends to start a call in the Windows desktop app and play a full match without opening a terminal. The host can speak and listen too.

1. **LAN voice · Done.** Capture stereo audio, encode it with Opus and relay it over UDP between two clients.
2. **Three-person calls · Done.** Give each remote speaker a decoder and mix overlapping voices before playback. The localhost test verifies that P3 receives P1 and P2 in the same block.
3. **Smooth playback · Next.** Buffer encoded packets per speaker and use sequence numbers to restore their order before decoding. Test how Opus fills a missing block while the other voices keep playing. Measure the extra delay on a real LAN.
4. **Host and join.** Start the relay and join it as a local client from the same command. Test graceful leave, forced close, and rejoining while other participants keep talking.
5. **LAN discovery and audio controls.** List named rooms on the network and keep manual IP and port entry available. Add headset selection, separate microphone and playback mute, and push-to-talk.
6. **Desktop app.** Build a lobby for choosing a display name, hosting a room, finding rooms or joining by address. Show who’s connected and speaking. Put device selection, mic and playback mute, push-to-talk and a leave button within reach during a call.
7. **Windows LAN alpha.** Test the packaged desktop app on a PC without the development toolchain. Play a match at a café and check joining, delay, dropouts, and recovery after someone closes the app.

### Desktop UI and UX after the alpha

I’ll use feedback from café matches to simplify joining, make call controls easier to find and add more room and audio settings.

- **Lobby.** See how many seats are free and which rooms require a password. Show why a join failed and let players retry without retyping their details.
- **Host a room.** Name the room, set a player limit and choose an optional password. Copy the join address to share with friends, lock the room once everyone arrives or end the call for everyone.
- **In a call.** Adjust each friend’s volume or mute them locally. Refine Stack’s two sound rays so it’s easy to tell who’s speaking even when voices overlap.
- **Settings.** Choose a microphone and headphones, test both devices, set input and output levels and assign keyboard shortcuts. On a shared café PC, choose whether to save preferences for next time.

### Spatial voice rooms

I want to give us the seats we couldn’t get at the café. Each player can pick a seat at a virtual table and invite a friend to **pull up a chair**. The host can suggest a different seat, and the player can accept or decline.

Each listener’s PC will pan voices and adjust their volume based on where people sit. In match mode, voices stay close in volume so a distant teammate’s callout is easy to hear. In café mode, moving closer to a group brings that conversation forward.

### Audio tools

- **Spectrum and EQ.** See which frequencies are loud right now and adjust the microphone or headphone sound independently.
- **Live spectrogram.** Watch frequencies change over time. A steady fan tone leaves a horizontal line, while a key tap can leave a short vertical streak.
- **Café soundcheck.** Record a short local mic preview before joining. Compare the same phrase with noise suppression on and off at matched loudness, then discard the preview.

### Browser calls

Start with small WebRTC rooms that guests can join from an invite link. Use measured bandwidth and concurrent room capacity to set limits on room creation and joins before a wider release.

## Feedback

Please report potential vulnerabilities privately using the [security policy](SECURITY.md).

I maintain Stack as a personal learning project. I welcome bug reports and suggestions through GitHub Issues. See the [issue forms](https://github.com/HuyN2105/Stack-RTC/issues/new/choose), [feedback guidelines](CONTRIBUTING.md) and [code of conduct](CODE_OF_CONDUCT.md).

## License

Stack is free to build and run under the [Stack license](LICENSE). I publish the source so people can follow my DSP learning journey. You need my written permission to modify or redistribute Stack or reuse its code in another app, including a free one.

The bundled libraries are available under their own licenses. See [Opus](third_party/opus/COPYING) and [PortAudio](third_party/portaudio/LICENSE.txt).
