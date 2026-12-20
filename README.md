# Stack

## Why I started Stack

My friends and I often go to internet cafés to play games together. It can be hard to get enough PCs next to each other, and even when we do, the café is usually too loud to talk over the game. Voice chat helps, but some of my friends don't have Discord accounts, and creating an account or signing in on a shared PC adds friction when we just want to start playing.

I started Stack to make it easier for us to get into a group call. It's also how I'm learning digital signal processing (DSP) through a project I want to use. I want to understand how microphone samples become something you can send over a network, how to mix several voices, and how to keep playback smooth when audio arrives late.

## Project description

Stack is a group voice chat app in development for friends who want to get into a call without creating accounts. The first version targets Windows PCs on the same local network. One friend will start a room on their PC. The others will join using the host’s LAN address and a display name. Everyone in the room, including the host, will be able to speak and listen at the same time.

### How a LAN call will work

PortAudio captures stereo microphone samples and reads from a playback queue in the same audio callback. A separate send thread takes 20 ms blocks from the capture queue, encodes them with Opus, and sends the packets over UDP. The host attaches the speaker’s participant ID, preserves the packet’s sequence number, and relays it to everyone else in the room.

For group playback, each listener will keep a separate Opus decoder and jitter buffer for each remote speaker. The jitter buffer gives late packets a short window to arrive before playback. If a packet misses its deadline, the decoder can fill in the gap for that speaker. The client will mix the decoded voices into one stream for the listener’s headphones.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/stack-lan-group-call-dark.png">
  <img src="docs/stack-lan-group-call.png" alt="Planned LAN group call. P1 and P2 send voice through the host, and P3 decodes and mixes the two streams.">
</picture>

![Full LAN voice flow. P2 captures stereo audio with PortAudio, encodes it with Opus, and sends it over UDP. The host forwards the packet to P1 and P3, who buffer, decode, mix, and play the audio.](docs/stack-voice-flow.png)

### Current status

The Windows prototype has a local Opus record-and-playback test and a live capture-to-playback path over UDP. Clients join with a display name and wait for the host to confirm the join before sending voice. The host tracks clients through heartbeats and reuses participant IDs when someone leaves or times out. The receive thread currently decodes packets as they arrive using one decoder and queues the resulting audio for playback.

The next milestone is to verify live audio between two PCs, then test a three-person call with overlapping speech. The `host` command currently starts the relay. To speak and listen on the hosting PC, run `join` in a second terminal.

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

## Repository layout

- `src/` contains the application entry point and implementation files.
- `include/` contains project headers. Audio and networking code use matching `audio/` and `net/` subdirectories under `src/` and `include/`.
- `third_party/` contains the Opus and PortAudio headers and static libraries used by CMake.
- `docs/` contains the group-call diagram and other documentation assets.

The `build/` directory and the dependency source trees under `external_files/` are local to each checkout.

## Roadmap

![Stack roadmap from local stereo audio and UDP rooms through live LAN calls, café testing, and a WebRTC browser version.](docs/stack-roadmap.png)

### First release · Windows LAN alpha

The goal is for three friends to start a call on the same network, with the host able to speak and listen. A console interface is enough for this release.

1. **Verify live voice on two PCs.** Use headsets and check that both people can speak and listen at the same time. Check for sender echo and compare playback with the local Opus test.
2. **Handle timing and mix multiple speakers.** Give each remote speaker a decoder and a jitter buffer. Use sequence numbers to handle late or missing packets and mix the voices before playback. Have P1 and P2 speak at the same time while P3 listens.
3. **Let the host join in one step.** Start the relay and join it as a local client from the same command. Test graceful leave, forced close, and rejoining while other participants keep talking.
4. **Make rooms easy to find and use.** Add room names and LAN discovery, with manual IP and port entry as a fallback. Add headset selection, mute, and push-to-talk. Test that discovery lists rooms without joining them.
5. **Package and test the alpha.** Try the Windows build on a PC without the development toolchain. Play a match together at a café and check joining, delay, dropouts, and recovery after someone closes the app.

### Later · Browser calls

Start with small WebRTC rooms that guests can join from an invite link. Use measured bandwidth and concurrent room capacity to set limits on room creation and joins before a wider release.

## License

Stack’s original code is shared here to document my learning. I haven’t granted a general license to reuse or redistribute that code. GitHub’s terms apply to viewing and forking the repository on GitHub.

The bundled libraries are available under their own licenses. See [Opus](third_party/opus/COPYING) and [PortAudio](third_party/portaudio/LICENSE.txt).
