#include <cmath>
#include <iostream>
#include <cstring>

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

int main() {
    // Initialization
    PaError err = Pa_Initialize();
    if (err != paNoError) {
        logger::error("PortAudio initialization failed: ", Pa_GetErrorText(err));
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

    if (runLoopback(inDevice, outDevice) != paNoError) {
        logger::error("Could not run loopback.", Pa_GetErrorText(err));
    }

    err = Pa_Terminate();
    if (err != paNoError) {
        logger::error("PortAudio terminate failed: ", Pa_GetErrorText(err));
    }

    return 0;
}
