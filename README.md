# Stack

## Why I started Stack

My friends and I often go to internet cafés to play games together. It can be hard to get enough PCs next to each other, and even when we do, the café is usually too loud to talk over the game. Voice chat helps, but some of my friends don't have Discord accounts, and creating an account or signing in on a shared PC adds friction when we just want to start playing.

I started Stack to make it easier for us to get into a group call. It's also how I'm learning digital signal processing (DSP) through a project I want to use. I want to understand how microphone samples become something you can send over a network, how to mix several voices, and how to keep playback smooth when audio arrives late.

## Project description

Stack is an account-free voice chat app for friends playing on the same local network. The Windows prototype supports live voice over LAN. One friend starts a room, and the others join using the host’s LAN address and a display name. The host can also join from a second terminal.

### How a LAN call works

The prototype already relays live voice over LAN. This flow follows one speaker’s audio from P1’s microphone to P2’s headphones. The same path runs in the opposite direction when P2 talks.

```mermaid
flowchart TD
    subgraph sender ["P1 · Sending client"]
        mic["Microphone"] --> capture["PortAudio callback<br/>Queue stereo PCM"]
        capture --> encode["Voice send thread<br/>Encode one 20 ms block with Opus"]
    end

    encode -->|UDP voice packet| relay["Room host<br/>Stamp speaker ID and relay to the other clients"]

    subgraph listener ["P2 · Listening client"]
        decode["Receive thread<br/>Decode Opus to stereo PCM"] --> queue["Playback queue<br/>Wait for two blocks at startup or after a gap"]
        queue --> playback["PortAudio callback<br/>Read PCM for output"]
        playback --> headphones["Headphones"]
    end

    relay -->|UDP voice packet| decode

    classDef audio fill:#102e2b,stroke:#5bcea3,color:#f0fff8
    classDef network fill:#202e4d,stroke:#84a8f0,color:#f4f7ff
    class mic,capture,encode,decode,queue,playback,headphones audio
    class relay network
```

The host confirms each join before the client sends voice. It tracks clients through heartbeats and reuses participant IDs when someone leaves or times out. When forwarding audio, it preserves the sender’s sequence number and skips the sender.

#### Next milestone · Three people talking

The prototype currently uses one Opus decoder per client. For overlapping speech, each listener will keep a jitter buffer and decoder for each remote speaker. The jitter buffer gives reordered packets time to arrive. If a packet misses its playback deadline, Opus can fill that speaker’s gap while the other voices keep playing.

```mermaid
flowchart TD
    p1["P1 sends Opus voice"] --> relay["Room host relays both streams"]
    p2["P2 sends Opus voice"] --> relay

    subgraph listener ["P3 · Listening client"]
        s1["P1 jitter buffer and Opus decoder"] --> mix["Mix PCM on P3's playback schedule"]
        s2["P2 jitter buffer and Opus decoder"] --> mix
        mix --> output["One 20 ms stereo block<br/>Playback queue → PortAudio → headphones"]
    end

    relay -->|P1 speaker ID| s1
    relay -->|P2 speaker ID| s2

    classDef audio fill:#102e2b,stroke:#5bcea3,color:#f0fff8
    classDef network fill:#202e4d,stroke:#84a8f0,color:#f4f7ff
    class p1,p2,s1,s2,mix,output audio
    class relay network
```

### Try the Windows prototype

Build with CMake 4.3 or newer, Ninja, and a 64-bit MinGW toolchain, such as the one bundled with CLion. Use a terminal where those tools are on `PATH`.

```powershell
cmake -S . -B build -G Ninja
cmake --build build
```

From the repository root, start the room in one terminal and join it from another. The relay uses UDP port `43872` by default, and `join` uses the default Windows microphone and output device.

```powershell
# Host terminal
.\build\Stack_RTC.exe host

# Client terminal on the hosting PC
.\build\Stack_RTC.exe join 127.0.0.1 "P1"

# Client terminal on another PC, using the host's LAN IPv4 address
.\build\Stack_RTC.exe join 192.168.1.50 "P2"
```

Replace `192.168.1.50` with the host’s address. Wait for the join confirmation, then press Enter when you want to leave. To test the microphone and codec locally, run `.\build\Stack_RTC.exe audio`.

## Tests

Run the tests from the repository root after configuring and building.

```powershell
ctest --test-dir build --output-on-failure
```

The tests cover packet parsing, audio queue behavior, an Opus round trip with a synthetic tone and UDP voice relay on localhost. They run without an audio device or a second PC.

## Repository layout

- `src/` contains the application entry point and implementation files.
- `include/` contains project headers. Audio and networking code use matching `audio/` and `net/` subdirectories under `src/` and `include/`.
- `third_party/` contains the Opus and PortAudio headers and static libraries used by CMake.
- `docs/` contains the roadmap image and other documentation assets.

The `build/` directory and the dependency source trees under `external_files/` are local to each checkout.

## Roadmap

<img src="docs/stack-roadmap.png" width="680" alt="Stack roadmap. Local stereo audio, UDP rooms and live LAN voice are complete. Three-person calls come next, followed by one-step hosting, LAN discovery and the Windows LAN alpha. The desktop app will cover hosting, discovery, optional room passwords, display names, call controls and audio settings. Spatial rooms, audio tools and browser calls follow.">

### First release · Windows LAN alpha

The goal is for three friends to start a call on the same network, with the host able to speak and listen. A console interface is enough for this release.

1. **Three-person calls.** Give each remote speaker a decoder and a jitter buffer. Use sequence numbers to handle late or missing packets and mix the voices before playback. Have P1 and P2 speak at the same time while P3 listens.
2. **Host and join.** Start the relay and join it as a local client from the same command. Test graceful leave, forced close, and rejoining while other participants keep talking.
3. **LAN discovery.** List named rooms on the network and keep manual IP and port entry available. Add headset selection, mute, and push-to-talk.
4. **Windows LAN alpha.** Test the packaged app on a PC without the development toolchain. Play a match at a café and check joining, delay, dropouts, and recovery after someone closes the app.

### Desktop app

After the console alpha, I want friends to be able to set up a call, play a match and leave without opening a terminal.

- **Lobby.** Pick a display name, scan for LAN rooms or join by address. See how many seats are free and which rooms require a password.
- **Host a room.** Name the room, set a player limit and choose an optional password. Copy the join address to share with friends, lock the room once everyone arrives or end the call for everyone.
- **In a call.** See who’s connected, mute your mic, toggle push-to-talk, adjust each friend’s volume or leave. Stack’s two sound rays will light up beside everyone speaking, even when voices overlap.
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

I maintain Stack as a personal learning project. I welcome bug reports and suggestions through GitHub Issues. See the [issue forms](https://github.com/HuyN2105/Stack-RTC/issues/new/choose), [feedback guidelines](CONTRIBUTING.md) and [code of conduct](CODE_OF_CONDUCT.md).

## License

Stack is free to build and run under the [Stack license](LICENSE). I publish the source so people can follow my DSP learning journey. You need my written permission to modify or redistribute Stack or reuse its code in another app, including a free one.

The bundled libraries are available under their own licenses. See [Opus](third_party/opus/COPYING) and [PortAudio](third_party/portaudio/LICENSE.txt).
