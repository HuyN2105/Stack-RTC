# Stack

## Why I started Stack

My friends and I often go to internet cafés to play games together. It can be hard to get enough PCs next to each other, and even when we do, the café is usually too loud to talk over the game. Voice chat helps, but some of my friends don't have Discord accounts, and creating an account or signing in on a shared PC adds friction when we just want to start playing.

I started Stack to make it easier for us to get into a group call. It's also how I'm learning digital signal processing (DSP) through a project I want to use. I've worked on physics simulations, graphics, and video in C++, and real-time audio gives me a new set of problems to work through. I want to understand how microphone samples become something you can send over a network, how to mix several voices, and how to keep playback smooth when audio arrives late.

## Project description

Stack is a group voice chat app in development for friends who want to get into a call without creating accounts. The first version targets Windows PCs on the same local network. One friend will start a room on their PC. The others will join using the host’s LAN address and a display name. Everyone in the room, including the host, will be able to speak and listen at the same time.

### How a LAN call will work

PortAudio captures microphone samples and plays audio through the selected output device. The client will collect the samples into short blocks, compress them with Opus, and send them to the host over UDP. The host will forward each speaker’s compressed packets to the other participants.

Each listener will keep a separate decoder and jitter buffer for each remote speaker. The jitter buffer holds packets briefly so that minor variations in arrival time don’t interrupt playback. When a packet misses its playback deadline, the decoder can fill in the gap and the other speakers can keep playing. The client mixes the decoded voices into one stream for the listener’s headphones.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/stack-lan-group-call-dark.png">
  <img src="docs/stack-lan-group-call.png" alt="Planned LAN group call. P1 and P2 send voice through the host, and P3 decodes and mixes the two streams.">
</picture>

### Current status

The C++ prototype captures microphone audio and plays it back locally with PortAudio. I’m using this loopback test to learn how audio callbacks, channel layouts, and device buffering affect playback. Opus is linked into the project, and the next milestone is to encode and decode a recording locally. Networking and group calls are planned.

## Repository layout

- `src/` contains the application entry point and implementation files.
- `include/` contains project headers. Audio headers and implementations both live under an `audio/` subdirectory.
- `third_party/` contains the Opus and PortAudio headers and static libraries used by CMake.
- `docs/` contains the group-call diagram and other documentation assets.

The `build/` directory and the dependency source trees under `external_files/` are local to each checkout.

## Roadmap

1. **Local audio and Opus.** Record PCM from a headset, encode and decode it through Opus, and compare the result with the original playback. Measure delay and check for audio dropouts.
2. **LAN rooms and live voice.** Build a console host and clients, then implement joining, leaving, and forwarding voice packets over UDP. Verify that a call keeps playing when a packet arrives late or goes missing.
3. **Group calling and café testing.** Give each speaker independent playback state and mix voices on each listener’s PC. Test with three people, including two speaking at once. Try headset selection and push-to-talk during a game at the café.
4. **Browser version.** Let friends open an invite link, pick a display name, and join a group call using WebRTC. Start with small rooms, then measure how many calls the service can handle and add limits on room creation and join attempts before opening it up more widely.

## License

Stack’s original code is shared here to document my learning. I haven’t granted a general license to reuse or redistribute that code. GitHub’s terms apply to viewing and forking the repository on GitHub.

The bundled libraries are available under their own licenses. See [Opus](third_party/opus/COPYING) and [PortAudio](third_party/portaudio/LICENSE.txt).
