//
// Created by HuyN on 12/14/2026.
//

#ifndef STACK_RTC_AUDIO_CODEC_H
#define STACK_RTC_AUDIO_CODEC_H

#ifndef APPLICATION
#define APPLICATION OPUS_APPLICATION_VOIP
#endif

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include <opus/opus.h>

class AudioCodec {
public:
    static constexpr unsigned int framesPerPacket = 960;

    AudioCodec() = default;
    ~AudioCodec();

    AudioCodec(const AudioCodec&) = delete;

    AudioCodec& operator=(const AudioCodec&) = delete;

    [[nodiscard]] int createEncoder(int sampleRate, int channels, int application = OPUS_APPLICATION_VOIP);
    [[nodiscard]] int createDecoder(int sampleRate, int channels);

    [[nodiscard]] int encode(const float *input, int frameSize, unsigned char *output, int maxOutputBytes) const;
    [[nodiscard]] int decode(const unsigned char* input, int inputBytes, float* output, int frameSize) const;

    static float bufferTrim(const float *bigBuffer, int framesPerBuffer, std::size_t bufferSize, int channels, long trimStart, int trimLengthMs);

private:
    OpusEncoder* encoder_ = nullptr;
    OpusDecoder* decoder_ = nullptr;
};

#endif //STACK_RTC_AUDIO_CODEC_H
