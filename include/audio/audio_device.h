//
// Created by HuyN on 12/11/2026.
//

#ifndef STACK_RTC_AUDIO_DEVICE_H
#define STACK_RTC_AUDIO_DEVICE_H

#include <cstddef>
#include <portaudio/portaudio.h>

struct RecordBuffer {
    float* recordBuffer = nullptr;
    std::size_t capacity = 0; // Capacity in interleaved samples.
    std::size_t bufferSize = 0;
    std::size_t playbackIndex = 0;
};

class AudioDevice {
    public:

    static constexpr unsigned int sampleRate = 48'000;
    static constexpr unsigned int channels = 2;

    AudioDevice() = default;
    ~AudioDevice();

    AudioDevice(const AudioDevice&) = delete;
    AudioDevice& operator=(const AudioDevice&) = delete;

    PaError openLoopback(PaDeviceIndex inputDevice, PaDeviceIndex outputDevice);
    [[nodiscard]] PaError start() const;
    [[nodiscard]] PaError stop() const;

    // PaError record(const char* filename, int durationSeconds);
    PaError openRecord(PaDeviceIndex inputDevice, PaDeviceIndex outputDevice, RecordBuffer* buffer);
    [[nodiscard]] PaError startRecord() const;
    [[nodiscard]] PaError stopRecord() const;
    PaError playRecord(PaDeviceIndex outputDevice, RecordBuffer* buffer);

private:
    PaStream* stream_ = nullptr;
};

#endif //STACK_RTC_AUDIO_DEVICE_H
