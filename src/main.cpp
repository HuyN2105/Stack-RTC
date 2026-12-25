#include <array>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include <opus/opus.h>
#include <portaudio/portaudio.h>

#include "audio/audio_codec.h"
#include "audio/audio_device.h"
#include "audio/audio_queue.h"
#include "net/room_client.h"
#include "net/room_host.h"
#include "utils/logger.hpp"

// Record a local clip, pass complete blocks through Opus and play the decoded result.
static PaError runRecord(PaDeviceIndex input, PaDeviceIndex output) {
    if (Pa_GetDeviceInfo(input) == nullptr || Pa_GetDeviceInfo(output) == nullptr)
        return paInvalidDevice;

    constexpr auto durationSeconds = 10;
    constexpr auto sampleRate = AudioDevice::sampleRate;
    constexpr auto channels = AudioDevice::channels;
    constexpr int opusFrames = sampleRate * 20 / 1000;
    constexpr std::size_t blockSamples = opusFrames * channels;

    std::vector<float> samples(durationSeconds * sampleRate * channels);
    std::vector<float> decodedSamples;
    AudioDevice::RecordBuffer recordBuffer{samples.data(), samples.size()};
    AudioDevice::RecordBuffer playbackBuffer;

    AudioDevice device;
    AudioCodec codec;

    if (const PaError err = device.openRecord(input, output, &recordBuffer); err != paNoError)
        return err;

    if (const PaError err = device.start(); err != paNoError)
        return err;

    Pa_Sleep(durationSeconds * 1000);

    if (const PaError err = device.stop(); err != paNoError)
        return err;

    logger::info("Recorded ", recordBuffer.bufferSize, " samples.");

    if (recordBuffer.bufferSize < blockSamples) {
        logger::error("Recording is shorter than one Opus frame.");
        return paBufferTooSmall;
    }

    if (const int error = codec.createEncoder(sampleRate, channels, OPUS_APPLICATION_VOIP);
        error != OPUS_OK) {
        logger::error("Opus encoder initialization failed: ", opus_strerror(error));
        return paInternalError;
    }
    if (const int error = codec.createDecoder(sampleRate, channels); error != OPUS_OK) {
        logger::error("Opus decoder initialization failed: ", opus_strerror(error));
        return paInternalError;
    }

    std::array<unsigned char, 4000> packet{};
    std::array<float, blockSamples> decodedBlock{};
    decodedSamples.reserve(recordBuffer.bufferSize);

    // Process complete 20 ms blocks directly from the interleaved recording.
    for (std::size_t offset = 0; offset + blockSamples <= recordBuffer.bufferSize; offset += blockSamples) {
        const int packetBytes = codec.encode(samples.data() + offset, opusFrames,
                                             packet.data(), static_cast<int>(packet.size()));
        if (packetBytes < 0) {
            logger::error("Opus encode failed: ", opus_strerror(packetBytes));
            return paInternalError;
        }

        const int decodedFrames = codec.decode(packet.data(), packetBytes, decodedBlock.data(), opusFrames);
        if (decodedFrames < 0) {
            logger::error("Opus decode failed: ", opus_strerror(decodedFrames));
            return paInternalError;
        }

        decodedSamples.insert(decodedSamples.end(), decodedBlock.begin(),
                              decodedBlock.begin() + decodedFrames * channels);
    }

    logger::info("Decoded ", decodedSamples.size(), " samples for playback.");
    playbackBuffer = {decodedSamples.data(), decodedSamples.size(), decodedSamples.size()};
    if (const PaError err = device.playRecord(output, &playbackBuffer); err != paNoError) {
        return err;
    }

    if (const PaError err = device.start(); err != paNoError)
        return err;

    Pa_Sleep(durationSeconds * 1000);

    return device.stop();
}

// List PortAudio devices and run the local test using the device indices below.
static int runAudioTest() {
    // Initialization
    PaError err = Pa_Initialize();
    if (err != paNoError) {
        logger::error("PortAudio initialization failed: ", Pa_GetErrorText(err));
        return EXIT_FAILURE;
    }

    int numDevices = Pa_GetDeviceCount();
    logger::info("Found " + std::to_string(numDevices) + " devices.");

    for (int i = 0; i < numDevices; i++) {
        const PaDeviceInfo *deviceInfo = Pa_GetDeviceInfo(i);
        logger::info("Device " + std::to_string(i) + ":\n"
                    + "    Name: " + deviceInfo->name + "\n"
                    + "    MaxInputChannels: " + std::to_string(deviceInfo->maxInputChannels) + "\n"
                    + "    MaxOutputChannels: " + std::to_string(deviceInfo->maxOutputChannels) + "\n"
                    + "    DefaultSampleRate: " + std::to_string(deviceInfo->defaultSampleRate));
    }

    constexpr int outDevice = 2;
    constexpr int inDevice = 3;

    const PaError recordError = runRecord(inDevice, outDevice);
    if (recordError != paNoError) {
        logger::error("Could not run record: ", Pa_GetErrorText(recordError));
    }

    err = Pa_Terminate();
    if (err != paNoError) {
        logger::error("PortAudio terminate failed: ", Pa_GetErrorText(err));
    }

    return recordError == paNoError && err == paNoError ? EXIT_SUCCESS : EXIT_FAILURE;
}

// Run the relay until Enter. A separate join client lets the host participate.
static int runHostTest() {
    RoomHost host;
    if (const int err = host.init(); err != STACK_UDP_SUCCESS) {
        std::cerr << "Could not bind the room host: " << err << '\n';
        return EXIT_FAILURE;
    }
    if (const int err = host.start(); err != STACK_UDP_SUCCESS) {
        std::cerr << "Could not start the room host: " << err << '\n';
        return EXIT_FAILURE;
    }

    std::cout << "Hosting on UDP port " << STACK_ROOM_PORT
              << ". Press Enter to stop." << std::endl;
    std::cin.get();
    return host.stop() == STACK_UDP_SUCCESS ? EXIT_SUCCESS : EXIT_FAILURE;
}

// Connect the default audio devices to a room through two shared PCM queues.
static int runJoinTest(const std::string& address, std::string_view name) {
    if (!stack::net::isValidParticipantName(name)) {
        std::cerr << "Use a display name of 1 to " << stack::net::maxParticipantNameBytes
                  << " bytes containing a visible character and no control characters.\n";
        return EXIT_FAILURE;
    }

    // Destruction runs in reverse order so the client and stream release the queues first.
    AudioQueue playbackQueue;
    AudioQueue captureQueue;
    AudioDevice audio;
    RoomClient client(captureQueue, playbackQueue);

    if (const auto err = audio.openVoiceStream(Pa_GetDefaultInputDevice(), Pa_GetDefaultOutputDevice(), captureQueue, playbackQueue); err != paNoError) {
        std::cerr << "Could not open voice playback: " << Pa_GetErrorText(err) << '\n';
        return EXIT_FAILURE;
    }
    if (const auto err = audio.start(); err != paNoError) {
        std::cerr << "Could not start audio playback: " << Pa_GetErrorText(err) << '\n';
        return EXIT_FAILURE;
    }

    if (const int err = client.init(); err != STACK_UDP_SUCCESS) {
        std::cerr << "Could not initialize the room client: " << err << '\n';
        return EXIT_FAILURE;
    }
    std::cout << "Joining " << address << ':' << STACK_ROOM_PORT
              << ". Wait for the reply, then press Enter to disconnect." << std::endl;
    if (const int err = client.connectToHost(address, STACK_ROOM_PORT, name); err != STACK_UDP_SUCCESS) {
        std::cerr << "Could not send JOIN: " << err << '\n';
        return EXIT_FAILURE;
    }

    std::cin.get();
    return client.disconnect() == STACK_UDP_SUCCESS ? EXIT_SUCCESS : EXIT_FAILURE;
}

// Choose the local audio test, room relay or voice client from the command line.
int main(int argc, char* argv[]) {
    if (argc == 1 || (argc == 2 && std::string_view(argv[1]) == "audio")) {
        return runAudioTest();
    }
    const std::string_view mode = argv[1];
    if (argc == 2 && mode == "host") {
        return runHostTest();
    }
    if (argc <= 4 && mode == "join") {
        if (const PaError err = Pa_Initialize(); err != paNoError) {
            logger::error("PortAudio initialization failed: ", Pa_GetErrorText(err));
            return EXIT_FAILURE;
        }

        // Keep PortAudio initialized until the local AudioDevice in runJoinTest has closed.
        const int joinResult = runJoinTest(argc >= 3 ? argv[2] : "127.0.0.1",
                                          argc == 4 ? argv[3] : "Guest");

        if (const PaError err = Pa_Terminate(); err != paNoError) {
            logger::error("PortAudio terminate failed: ", Pa_GetErrorText(err));
            return EXIT_FAILURE;
        }
        return joinResult;
    }

    std::cerr << "Usage: Stack_RTC [audio | host | join [host-ip [name]]]\n";
    return EXIT_FAILURE;
}
