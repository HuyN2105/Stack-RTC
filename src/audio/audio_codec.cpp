//
// Created by HuyN on 12/17/2026.
//

#include "audio/audio_codec.h"

#include <algorithm>
#include <cstdint>

#include "audio/audio_device.h"

namespace {

}

AudioCodec::~AudioCodec() {
    if (encoder_) {
        opus_encoder_destroy(encoder_);
        encoder_ = nullptr;
    }

    if (decoder_) {
        opus_decoder_destroy(decoder_);
        decoder_ = nullptr;
    }
}

bool AudioCodec::createEncoder(const int sampleRate, const int channels, const int application) {
    if (!encoder_) {
        int err;
        encoder_ = opus_encoder_create(sampleRate, channels, application, &err);
        if (err != OPUS_OK) {
            encoder_ = nullptr;
            return false;
        }
    }
    return true;
}

bool AudioCodec::createDecoder(const int sampleRate, const int channels) {
    if (!decoder_) {
        int err;
        decoder_ = opus_decoder_create(sampleRate, channels, &err);
        if (err != OPUS_OK) {
            decoder_ = nullptr;
            return false;
        }
    }
    return true;
}

int AudioCodec::encode(const float *input, int framesPerBuffer, unsigned char *output, int maxOutputBytes) const {
    if (!encoder_) {
        return OPUS_INVALID_STATE;
    }

    return opus_encode_float(encoder_, input, framesPerBuffer, output, maxOutputBytes);
}

int AudioCodec::decode(const unsigned char *input, int inputBytes, float *output, int frameSize) const {
    if (!decoder_) {
        return OPUS_INVALID_STATE;
    }

    return opus_decode_float(decoder_, input, inputBytes, output, frameSize, 0);
}

float AudioCodec::bufferTrim(const float* bigBuffer, int framesPerBuffer, size_t bufferSize, int channels, long trimStart, int trimLengthMs) {

    // 1000 / SAMPLE_RATE = milliseconds per sample
    // milliseconds per sample * framesPerBuffer = milliseconds per small buffer
    // trimLengthMs / milliseconds per small buffer = number of small buffers to trim

    const auto trimFrames = (trimLengthMs * SAMPLE_RATE) / 1000;
    const auto trimSamples = trimFrames * channels;

    const long trimEnd = std::min(trimStart + trimSamples, static_cast<long>(bufferSize));
    auto* trimBuffer = new float[trimSamples];
    for (int i = trimStart; i < trimEnd; i++) {
        trimBuffer[i - trimStart] = bigBuffer[i];
    }
    const float result = *trimBuffer;
    delete[] trimBuffer;
    return result;
}