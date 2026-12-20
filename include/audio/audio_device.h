//
// Created by HuyN on 12/11/2026.
//

#ifndef STACK_RTC_AUDIO_DEVICE_H
#define STACK_RTC_AUDIO_DEVICE_H

#ifndef SAMPLE_RATE
#define SAMPLE_RATE 48'000
#endif

#ifndef FRAMES_PER_BUFFER
#define FRAMES_PER_BUFFER 240 // @ 48kHz will be 5ms for each buffer | 200 buffer/sec
#endif

#include <cstddef>
#include <portaudio/portaudio.h>
#include <algorithm>
#include <cstring>
#include "portaudio/portaudio.h"
#include "utils/logger.hpp"
#include "audio/audio_queue.h"

class AudioDevice {
    public:
    struct RecordBuffer {
        float* recordBuffer = nullptr;
        std::size_t capacity = 0; // Capacity in interleaved samples.
        std::size_t bufferSize = 0;
        std::size_t playbackIndex = 0;
    };

    static constexpr unsigned int sampleRate = SAMPLE_RATE;
    static constexpr unsigned int channels = 2;

    AudioDevice() = default;
    ~AudioDevice();

    AudioDevice(const AudioDevice&) = delete;
    AudioDevice& operator=(const AudioDevice&) = delete;

    PaError openLoopback(PaDeviceIndex inputDevice, PaDeviceIndex outputDevice);
    [[nodiscard]] PaError start() const;
    [[nodiscard]] PaError stop() const;

    PaError openRecord(PaDeviceIndex inputDevice, PaDeviceIndex outputDevice, RecordBuffer* buffer);
    [[nodiscard]] PaError startRecord() const;
    [[nodiscard]] PaError stopRecord() const;
    PaError playRecord(PaDeviceIndex outputDevice, RecordBuffer* buffer);

    PaError openVoiceStream(PaDeviceIndex inputDevice, PaDeviceIndex outputDevice, AudioQueue &captureQueue, AudioQueue &playbackQueue);

    static PaError stereoToMono(const RecordBuffer* stereoBuffer, RecordBuffer* monoBuffer);
private:
    PaStream* stream_ = nullptr;

    struct VoiceStreamData {
        AudioQueue* capture;
        AudioQueue* playback;
        bool playbackBuffered = false;
    };
    VoiceStreamData voiceStreamData_{};

    static int voiceStreamCallback(
        const void* inputBuffer, void* outputBuffer, unsigned long frameCount,
        const PaStreamCallbackTimeInfo* timeInfo, PaStreamCallbackFlags statusFlags,
        void* userData);
};

#endif //STACK_RTC_AUDIO_DEVICE_H
