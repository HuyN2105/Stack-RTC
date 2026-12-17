//
// Created by HuyN on 12/14/2026.
//

#ifndef STACK_RTC_AUDIO_CODEC_H
#define STACK_RTC_AUDIO_CODEC_H

#ifndef APPLICATION
#define APPLICATION OPUS_APPLICATION_VOIP
#endif

#include <opus/opus.h>

class AudioCodec {
public:
    AudioCodec() = default;
    ~AudioCodec();

    AudioCodec(const AudioCodec&) = delete;

    AudioCodec& operator=(const AudioCodec&) = delete;

    bool createEncoder(int sampleRate, int channels, int application);
    bool createDecoder(int sampleRate, int channels);

    [[nodiscard]] int encode(const float *input, int frameSize, unsigned char *output, int maxOutputBytes) const;
    [[nodiscard]] int decode(const unsigned char* input, int inputBytes, float* output, int frameSize) const;

private:
    OpusEncoder* encoder_;
    OpusDecoder* decoder_;
};

#endif //STACK_RTC_AUDIO_CODEC_H
