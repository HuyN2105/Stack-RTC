# Stack

## Why I started Stack

My friends and I often go to internet cafés to play games together. It can be hard to get enough PCs next to each other, and even when we do, the café is usually too loud to talk over the game. Voice chat helps, but some of my friends don't have Discord accounts, and creating an account or signing in on a shared PC adds friction when we just want to start playing.

I started Stack to make it easier for us to get into a group call. It's also how I'm learning digital signal processing (DSP) through a project I want to use. I want to understand how microphone samples become something you can send over a network, how to mix several voices, and how to keep playback smooth when audio arrives late.

## Project description

Stack is a group voice chat app in development for friends who want to get into a call without creating accounts. The first version targets Windows PCs on the same local network. One friend will start a room on their PC. The others will join using the host’s LAN address and a display name. Everyone in the room, including the host, will be able to speak and listen at the same time.

### How a LAN call will work

PortAudio captures microphone samples and plays audio through the selected output device. The client will collect the samples into short blocks, compress them with Opus, and send them to the host over UDP. The host will forward each speaker’s compressed packets to the other participants.

Each listener will keep a separate decoder and jitter buffer for each remote speaker. The jitter buffer holds packets briefly so that minor variations in arrival time don’t interrupt playback. When a packet misses its playback deadline, the decoder can fill in the gap and the other speakers can keep playing. The client mixes the decoded voices into one stream for the listener’s headphones.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/stack-lan-group-call-dark.png">
  <img src="docs/stack-lan-group-call.png" alt="Planned LAN group call. P1 and P2 send voice through the host, and P3 decodes and mixes the two streams.">
</picture>

![Full LAN voice flow. P2 captures stereo audio with PortAudio, encodes it with Opus, and sends it over UDP. The host forwards the packet to P1 and P3, who buffer, decode, mix, and play the audio.](docs/stack-voice-flow.png)

### Current status

The C++ prototype records stereo microphone audio with PortAudio, encodes and decodes it through Opus in 20 ms blocks, and plays the decoded recording locally. The next milestone is to get three clients exchanging test messages through a UDP room host.

## Repository layout

- `src/` contains the application entry point and implementation files.
- `include/` contains project headers. Audio headers and implementations both live under an `audio/` subdirectory.
- `third_party/` contains the Opus and PortAudio headers and static libraries used by CMake.
- `docs/` contains the group-call diagram and other documentation assets.

The `build/` directory and the dependency source trees under `external_files/` are local to each checkout.

## Roadmap

![Stack roadmap. Local stereo audio is done. The UDP room prototype is next, followed by recorded and live LAN voice, a three-person call, café testing, a WebRTC browser version, and a public beta.](docs/stack-roadmap.png)

- **UDP room test.** Run the host and three clients on one PC. When P1 sends a numbered message, P2 and P3 should receive it once and P1 should receive no copy. Repeat with each client as the sender.
- **Recorded voice test.** Send one Opus packet every 20 ms. Start on the same PC, then move the receiver to a second PC on the LAN. Check the received sequence numbers and compare playback with the local Opus test.
- **Live group test.** Have P1 and P2 speak at the same time while P3 listens. Drop or delay a packet from one speaker and check that the other voice keeps playing. Add join and leave handling so clients can discard playback state for someone who leaves.
- **Café trial.** Check whether the café PCs can reach the host. Test headset selection and push-to-talk, then measure delay and listen for dropouts during a game.
- **Browser beta.** Start with small invite-only rooms. Use the measured bandwidth and concurrent room capacity to set limits on room creation and joins before a wider release.

## License

Stack’s original code is shared here to document my learning. I haven’t granted a general license to reuse or redistribute that code. GitHub’s terms apply to viewing and forking the repository on GitHub.

The bundled libraries are available under their own licenses. See [Opus](third_party/opus/COPYING) and [PortAudio](third_party/portaudio/LICENSE.txt).
