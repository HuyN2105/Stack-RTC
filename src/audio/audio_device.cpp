//
// Created by HuyN on 12/11/2026.
//

#include "audio/audio_device.h"

#include "audio/audio_codec.h"

namespace {
    constexpr auto channels = AudioDevice::channels;
    // Keep one packet of headroom for uneven arrivals during a call.
    constexpr auto voicePlaybackStartSamples = 2 * AudioCodec::framesPerPacket * channels;

    // Monitor the microphone directly and fill missing input with silence.
    int loopbackCallBack(const void* input, void* output,
                        unsigned long frameCount, // framesPerBuffer
                        const PaStreamCallbackTimeInfo* timeInfo,
                        PaStreamCallbackFlags statusFlags,
                        void *) {

        const auto *in = static_cast<const float *>(input);
        auto *out = static_cast<float *>(output);

        const unsigned sample_count = frameCount * channels;

        if (in) {
            std::copy_n(in, sample_count, out);
        } else {
            std::fill_n(out, sample_count, 0.0f);
        }

        return paContinue;
    }

    // Monitor live input while copying only the samples that fit in the recording.
    int recordCallBack(const void* input, void* output,
                       unsigned long frameCount, // framesPerBuffer
                       const PaStreamCallbackTimeInfo* timeInfo,
                       PaStreamCallbackFlags statusFlags,
                       void* buffer) {
        const auto* in = static_cast<const float *>(input);
        auto* out = static_cast<float *>(output);

        auto& recording = *static_cast<AudioDevice::RecordBuffer*>(buffer);
        const auto sampleCount = static_cast<std::size_t>(frameCount) * channels;
        const auto samplesToWrite = std::min(sampleCount, recording.capacity - recording.bufferSize);
        auto* destination = recording.recordBuffer + recording.bufferSize;

        if (in) {
            std::copy_n(in, sampleCount, out);
            std::copy_n(in, samplesToWrite, destination);
        } else {
            std::fill_n(out, sampleCount, 0.0f);
            std::fill_n(destination, samplesToWrite, 0.0f);
        }

        recording.bufferSize += samplesToWrite;

        return paContinue;
    }

    // Advance the playback cursor and pad the last partial callback with silence.
    int recordPlaybackCallBack(const void* input, void* output,
                       unsigned long frameCount, // framesPerBuffer
                       const PaStreamCallbackTimeInfo* timeInfo,
                       PaStreamCallbackFlags statusFlags,
                       void* buffer) {
        auto* out = static_cast<float *>(output);

        auto& recording = *static_cast<AudioDevice::RecordBuffer*>(buffer);
        const auto sampleCount = static_cast<std::size_t>(frameCount) * channels;
        const auto samplesToRead = std::min(sampleCount, recording.bufferSize - recording.playbackIndex);
        std::copy_n(recording.recordBuffer + recording.playbackIndex, samplesToRead, out);
        std::fill_n(out + samplesToRead, sampleCount - samplesToRead, 0.0f);
        recording.playbackIndex += samplesToRead;

        return paContinue;
    }

    // Drain a playback-only queue for an output stream.
    int voicePlaybackCallback(
    const void*, void* output, unsigned long frameCount,
    const PaStreamCallbackTimeInfo*, PaStreamCallbackFlags, void* userData)
    {
        auto& queue = *static_cast<AudioQueue*>(userData);
        auto* samples = static_cast<float*>(output);
        queue.popInto({samples, frameCount * AudioDevice::channels});
        return paContinue;
    }
}

// Close the stream while PortAudio is still initialized.
AudioDevice::~AudioDevice() {
    if (stream_){
        Pa_CloseStream(stream_);
    }
}

// Open both devices for a direct microphone monitoring test.
PaError AudioDevice::openLoopback(const PaDeviceIndex inputDevice, const PaDeviceIndex outputDevice) {
    if (Pa_GetDeviceInfo(inputDevice) == nullptr || Pa_GetDeviceInfo(outputDevice) == nullptr)
        return paInvalidDevice;

    PaStreamParameters inputDeviceParameters;
    PaStreamParameters outputDeviceParameters;

    memset(&inputDeviceParameters, 0, sizeof(inputDeviceParameters));
    inputDeviceParameters.channelCount = channels;
    inputDeviceParameters.device = inputDevice;
    inputDeviceParameters.sampleFormat = paFloat32;
    inputDeviceParameters.suggestedLatency = Pa_GetDeviceInfo(inputDevice)->defaultLowInputLatency;
    inputDeviceParameters.hostApiSpecificStreamInfo = nullptr;

    memset(&outputDeviceParameters, 0, sizeof(outputDeviceParameters));
    outputDeviceParameters.channelCount = channels;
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

PaError AudioDevice::start() const {
    return stream_ ? Pa_StartStream(stream_) : paBadStreamPtr;
}

PaError AudioDevice::stop() const {
    return stream_ ? Pa_StopStream(stream_) : paBadStreamPtr;
}

// Attach caller-owned recording storage and reset its cursors before capture.
PaError AudioDevice::openRecord(const PaDeviceIndex inputDevice, const PaDeviceIndex outputDevice, RecordBuffer *buffer) {
    if (!buffer || !buffer->recordBuffer || buffer->capacity == 0 || buffer->capacity % channels != 0)
        return paBadBufferPtr;

    if (stream_) {
        if (!Pa_IsStreamStopped(stream_)) {
            Pa_StopStream(stream_);
        }
        Pa_CloseStream(stream_);
        stream_ = nullptr;
    }
    if (Pa_GetDeviceInfo(inputDevice) == nullptr || Pa_GetDeviceInfo(outputDevice) == nullptr)
        return paInvalidDevice;

    buffer->bufferSize = 0;
    buffer->playbackIndex = 0;

    PaStreamParameters inputDeviceParameters;
    PaStreamParameters outputDeviceParameters;

    memset(&inputDeviceParameters, 0, sizeof(inputDeviceParameters));
    inputDeviceParameters.channelCount = channels;
    inputDeviceParameters.device = inputDevice;
    inputDeviceParameters.sampleFormat = paFloat32;
    inputDeviceParameters.suggestedLatency = Pa_GetDeviceInfo(inputDevice)->defaultLowInputLatency;
    inputDeviceParameters.hostApiSpecificStreamInfo = nullptr;

    memset(&outputDeviceParameters, 0, sizeof(outputDeviceParameters));
    outputDeviceParameters.channelCount = channels;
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
                recordCallBack,
                buffer);
}

PaError AudioDevice::startRecord() const {
    return stream_ ? Pa_StartStream(stream_) : paBadStreamPtr;
}

PaError AudioDevice::stopRecord() const {
    return stop();
}

// Replace the recording stream with an output stream for the saved samples.
PaError AudioDevice::playRecord(const PaDeviceIndex outputDevice, RecordBuffer *buffer) {
    if (!buffer || !buffer->recordBuffer || buffer->bufferSize > buffer->capacity || buffer->bufferSize % channels != 0)
        return paBadBufferPtr;

    const auto* outputDeviceInfo = Pa_GetDeviceInfo(outputDevice);
    if (!outputDeviceInfo)
        return paInvalidDevice;

    if (stream_) {
        if (!Pa_IsStreamStopped(stream_)) {
            Pa_StopStream(stream_);
        }
        Pa_CloseStream(stream_);
        stream_ = nullptr;
    }

    buffer->playbackIndex = 0;
    const PaStreamParameters outputDeviceParameters = {
        .device = outputDevice,
        .channelCount = channels,
        .sampleFormat = paFloat32,
        .suggestedLatency = outputDeviceInfo->defaultLowOutputLatency,
        .hostApiSpecificStreamInfo = nullptr,
    };

    return Pa_OpenStream(&stream_,
                nullptr,
                &outputDeviceParameters,
                SAMPLE_RATE,
                FRAMES_PER_BUFFER,
                paNoFlag,
                recordPlaybackCallBack,
                buffer);
}

// Use one full-duplex stream to capture the local mic and play remote voices.
PaError AudioDevice::openVoiceStream(const PaDeviceIndex inputDevice, const PaDeviceIndex outputDevice, AudioQueue& captureQueue, AudioQueue& playbackQueue) {
    const auto* outputDeviceInfo = Pa_GetDeviceInfo(outputDevice);
    const auto* inputDeviceInfo = Pa_GetDeviceInfo(inputDevice);
    if (!outputDeviceInfo || !inputDeviceInfo)
        return paInvalidDevice;

    if (stream_) {
        if (!Pa_IsStreamStopped(stream_)) {
            Pa_StopStream(stream_);
        }
        Pa_CloseStream(stream_);
        stream_ = nullptr;
    }

    const PaStreamParameters outputDeviceParameters = {
        .device = outputDevice,
        .channelCount = channels,
        .sampleFormat = paFloat32,
        .suggestedLatency = outputDeviceInfo->defaultLowOutputLatency,
        .hostApiSpecificStreamInfo = nullptr,
    };

    const PaStreamParameters inputDeviceParameters = {
        .device = inputDevice,
        .channelCount = channels,
        .sampleFormat = paFloat32,
        // Request the minimum host buffering, matching the tested WASAPI setting.
        .suggestedLatency = 0.0,
        .hostApiSpecificStreamInfo = nullptr,
    };

    // Store callback state on the device so it survives this function call.
    voiceStreamData_ = {&captureQueue, &playbackQueue};

    return Pa_OpenStream(
        &stream_,
        &inputDeviceParameters,
        &outputDeviceParameters,
        sampleRate,
        FRAMES_PER_BUFFER,
        paNoFlag,
        voiceStreamCallback,
        &voiceStreamData_
        );
}

// Move PCM only. The client workers handle Opus, UDP and mixing outside this callback.
int AudioDevice::voiceStreamCallback(
    const void* input, void* output, unsigned long frameCount,
    const PaStreamCallbackTimeInfo*, PaStreamCallbackFlags, void* userData)
{
    auto& [capture, playback, playbackBuffered] = *static_cast<VoiceStreamData*>(userData);
    const auto sampleCount = static_cast<size_t>(frameCount) * channels;

    if (input) {
        capture->tryPush({
            static_cast<const float*>(input), sampleCount
        });
    }

    const auto outputSamples = std::span{static_cast<float*>(output), sampleCount};
    // Prime with 40 ms of audio at startup and after a short read to absorb uneven arrivals.
    if (!playbackBuffered && playback->availableSamples() < voicePlaybackStartSamples) {
        std::ranges::fill(outputSamples, 0.0f);
        return paContinue;
    }

    // A short read fills the rest with silence and triggers buffering on the next callback.
    playbackBuffered = playback->popInto(outputSamples) == sampleCount;

    return paContinue;
}

// Average each stereo pair and write the same value to both interleaved channels.
PaError AudioDevice::stereoToMono(const RecordBuffer *stereoBuffer, RecordBuffer *monoBuffer) {
    const auto* stereoData = static_cast<float *>(stereoBuffer->recordBuffer);
    auto* monoData = static_cast<float *>(monoBuffer->recordBuffer);

    monoBuffer->bufferSize = stereoBuffer->bufferSize;

    for (int i = 0; i < stereoBuffer->bufferSize; i+=2) {
        float mono = (stereoData[i] + stereoData[i + 1]) / 2.0f;
        monoData[i] = mono;
        monoData[i + 1] = mono;
    }

    return paNoError;
}
