#include <cmath>
#include <iostream>
#include <cstring>
#include <cstdlib>
#include <vector>

#include <opus/opus.h>
#include <portaudio/portaudio.h>
#include <utils/logger.hpp>
#include <audio/audio_device.h>

constexpr int SAMPLE_RATE = 48000;
constexpr int FRAMES_PER_BUFFER = 256;

using std::cout, std::endl;

static PaError runLoopback(PaDeviceIndex input, PaDeviceIndex output) {
    if (Pa_GetDeviceInfo(input) == nullptr || Pa_GetDeviceInfo(output) == nullptr)
        return paInvalidDevice;

    AudioDevice device;

    if (const PaError err = device.openLoopback(input, output); err != paNoError)
        return err;

    if (const PaError err = device.start(); err != paNoError)
        return err;

    Pa_Sleep(10 * 1000);

    return device.stop();
}

static PaError runRecord(PaDeviceIndex input, PaDeviceIndex output) {
    if (Pa_GetDeviceInfo(input) == nullptr || Pa_GetDeviceInfo(output) == nullptr)
        return paInvalidDevice;

    constexpr auto durationSeconds = 10;
    std::vector<float> samples(durationSeconds * AudioDevice::sampleRate * AudioDevice::channels);
    RecordBuffer recordBuffer{samples.data(), samples.size()};
    AudioDevice device;

    if (const PaError err = device.openRecord(input, output, &recordBuffer); err != paNoError)
        return err;

    if (const PaError err = device.start(); err != paNoError)
        return err;

    Pa_Sleep(durationSeconds * 1000);

    if (const PaError err = device.stop(); err != paNoError)
        return err;

    logger::info("Recorded ", recordBuffer.bufferSize, " samples.");

    if (const PaError err = device.playRecord(output, &recordBuffer); err != paNoError) {
        return err;
    }

    if (const PaError err = device.start(); err != paNoError)
        return err;

    Pa_Sleep(durationSeconds * 1000);

    return device.stop();
}

int main() {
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
