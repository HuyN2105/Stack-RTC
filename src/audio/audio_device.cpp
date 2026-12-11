//
// Created by HuyN on 12/11/2026.
//

#include <audio/audio_device.h>

#include "portaudio/portaudio.h"
#include "utils/logger.hpp"

#include <algorithm>
#include <cstring>

namespace {
    constexpr int channels = 2;
    constexpr unsigned int SAMPLE_RATE = 48000;
    constexpr unsigned int FRAMES_PER_BUFFER = 256;

    int loopbackCallBack(const void* input, void* output,
                        unsigned long frameCount, // framesPerBuffer
                        const PaStreamCallbackTimeInfo* timeInfo,
                        PaStreamCallbackFlags statusFlags,
                        void *) {

        const auto *in = static_cast<const float *>(input);
        auto *out = static_cast<float *>(output);

        const unsigned sample_count = frameCount * 2;

        if (in) {
            std::copy_n(in, sample_count, out);
        } else {
            std::fill_n(out, sample_count, 0.0f);
        }

        return paContinue;
    }
}

AudioDevice::~AudioDevice() {
    if (stream_){
        Pa_CloseStream(stream_);
    }
}

PaError AudioDevice::openLoopback(const PaDeviceIndex inputDevice, const PaDeviceIndex outputDevice) {
    if (Pa_GetDeviceInfo(inputDevice) == nullptr || Pa_GetDeviceInfo(outputDevice) == nullptr)
        return paInvalidDevice;

    PaStreamParameters inputDeviceParameters;
    PaStreamParameters outputDeviceParameters;

    memset(&inputDeviceParameters, 0, sizeof(inputDeviceParameters));
    inputDeviceParameters.channelCount = 2;
    inputDeviceParameters.device = inputDevice;
    inputDeviceParameters.sampleFormat = paFloat32;
    inputDeviceParameters.suggestedLatency = Pa_GetDeviceInfo(inputDevice)->defaultLowInputLatency;
    inputDeviceParameters.hostApiSpecificStreamInfo = nullptr;

    memset(&outputDeviceParameters, 0, sizeof(outputDeviceParameters));
    outputDeviceParameters.channelCount = 2;
    outputDeviceParameters.device = outputDevice;
    outputDeviceParameters.sampleFormat = paFloat32;
    outputDeviceParameters.suggestedLatency = Pa_GetDeviceInfo(outputDevice)->defaultLowOutputLatency;
    outputDeviceParameters.hostApiSpecificStreamInfo = nullptr;

    return Pa_OpenStream(&stream_,
                &inputDeviceParameters,
                &outputDeviceParameters,
                SAMPLE_RATE,
                FRAMES_PER_BUFFER,
                paNoFlag,
                loopbackCallBack,
                nullptr);
}

PaError AudioDevice::openLoopback(const PaDeviceIndex deviceIndex) {
    if (Pa_GetDeviceInfo(deviceIndex) == nullptr)
        return paInvalidDevice;

    PaStreamParameters inputDeviceParameters;
    PaStreamParameters outputDeviceParameters;

    memset(&inputDeviceParameters, 0, sizeof(inputDeviceParameters));
    inputDeviceParameters.channelCount = 2;
    inputDeviceParameters.device = deviceIndex;
    inputDeviceParameters.sampleFormat = paFloat32;
    inputDeviceParameters.suggestedLatency = Pa_GetDeviceInfo(deviceIndex)->defaultLowInputLatency;
    inputDeviceParameters.hostApiSpecificStreamInfo = nullptr;

    memset(&outputDeviceParameters, 0, sizeof(outputDeviceParameters));
    outputDeviceParameters.channelCount = 2;
    outputDeviceParameters.device = deviceIndex;
    outputDeviceParameters.sampleFormat = paFloat32;
    outputDeviceParameters.suggestedLatency = Pa_GetDeviceInfo(deviceIndex)->defaultLowOutputLatency;
    outputDeviceParameters.hostApiSpecificStreamInfo = nullptr;

    return Pa_OpenStream(&stream_,
                &inputDeviceParameters,
                &outputDeviceParameters,
                SAMPLE_RATE,
                FRAMES_PER_BUFFER,
                paNoFlag,
                loopbackCallBack,
                nullptr);
}

PaError AudioDevice::start() const {
    return stream_ ? Pa_StartStream(stream_) : paBadStreamPtr;
}

PaError AudioDevice::stop() const {
    return stream_ ? Pa_StopStream(stream_) : paBadStreamPtr;
}
