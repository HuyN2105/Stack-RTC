//
// Created by HuyN on 12/11/2026.
//

#ifndef STACK_RTC_AUDIO_DEVICE_H
#define STACK_RTC_AUDIO_DEVICE_H

#include <portaudio/portaudio.h>

class AudioDevice {
    public:

    AudioDevice() = default;
    ~AudioDevice();

    AudioDevice(const AudioDevice&) = delete;
    AudioDevice& operator=(const AudioDevice&) = delete;

    PaError openLoopback(PaDeviceIndex inputDevice, PaDeviceIndex outputDevice);
    PaError openLoopback(PaDeviceIndex deviceIndex);
    [[nodiscard]] PaError start() const;
    [[nodiscard]] PaError stop() const;

private:
    PaStream* stream_ = nullptr;
};

#endif //STACK_RTC_AUDIO_DEVICE_H
