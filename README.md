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

The C++ prototype records stereo microphone audio with PortAudio, encodes and decodes it through Opus in 20 ms blocks, and plays the decoded recording locally. The UDP host already supports joining with a display name, leaving, heartbeats, and reusing participant IDs after a timeout. The next milestone is to forward numbered test packets between three clients.

## Repository layout

- `src/` contains the application entry point and implementation files.
- `include/` contains project headers. Audio headers and implementations both live under an `audio/` subdirectory.
- `third_party/` contains the Opus and PortAudio headers and static libraries used by CMake.
- `docs/` contains the group-call diagram and other documentation assets.

The `build/` directory and the dependency source trees under `external_files/` are local to each checkout.

## Roadmap

![Stack roadmap. Local stereo audio is done. The UDP room prototype is next, followed by recorded and live LAN voice, a three-person call, café testing, a WebRTC browser version, and a public beta.](docs/stack-roadmap.png)

### First release · Windows LAN alpha

The goal is for three friends to start a call on the same network, with the host able to speak and listen. A console interface is enough for this release.

1. **Finish UDP forwarding.** Send numbered test packets through the host. With three clients connected, verify that a packet reaches the other two and the sender receives no copy. Check graceful leave, forced close, and rejoining while the other clients keep their IDs.
2. **Play recorded voice on a second PC.** Send one Opus packet every 20 ms. Preserve its sequence number and have the host attach the sender ID. Compare the receiver’s playback with the local Opus test.
3. **Make a live two-way call.** Queue microphone samples for encoding and keep playback running as packets arrive. Test that each person can speak while hearing the other, including when a packet arrives late or goes missing.
4. **Get three people talking.** Make the host command start the relay and join it as a local client. Give each speaker a separate jitter buffer and decoder. Have P1 and P2 talk at the same time while P3 listens, then have one speaker leave and rejoin during the call.
5. **Make rooms easy to find and use.** Add room names and LAN discovery, with manual IP and port entry as a fallback. Add headset selection, mute, and push-to-talk. Test that discovery lists rooms without joining them.
6. **Package and test the alpha.** Try the Windows build on a PC without the development toolchain. Include quick-start commands and troubleshooting for device selection and LAN connectivity. Play a match together at a café and check joining, delay, dropouts, and recovery after someone closes the app.

### Later · Browser calls

Start with small WebRTC rooms that guests can join from an invite link. Use measured bandwidth and concurrent room capacity to set limits on room creation and joins before a wider release.

## License

Stack’s original code is shared here to document my learning. I haven’t granted a general license to reuse or redistribute that code. GitHub’s terms apply to viewing and forking the repository on GitHub.

The bundled libraries are available under their own licenses. See [Opus](third_party/opus/COPYING) and [PortAudio](third_party/portaudio/LICENSE.txt).
