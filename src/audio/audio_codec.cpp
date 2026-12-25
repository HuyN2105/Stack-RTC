//
// Created by HuyN on 12/17/2026.
//

#include "audio/audio_codec.h"

#include "audio/audio_device.h"

namespace {

}

// Release each Opus handle this instance successfully created.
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

// Keep encoder history across consecutive microphone blocks.
int AudioCodec::createEncoder(const int sampleRate, const int channels, const int application) {
    if (encoder_) {
        return OPUS_OK;
    }

    int error = OPUS_OK;
    encoder_ = opus_encoder_create(sampleRate, channels, application, &error);
    return error;
}

// Create one stateful decoder for a single speaker's stream.
int AudioCodec::createDecoder(const int sampleRate, const int channels) {
    if (decoder_) {
        return OPUS_OK;
    }

    int error = OPUS_OK;
    decoder_ = opus_decoder_create(sampleRate, channels, &error);
    return error;
}

// Pass frames per channel to Opus and return encoded bytes or a negative error.
int AudioCodec::encode(const float *input, int framesPerBuffer, unsigned char *output, int maxOutputBytes) const {
    if (!encoder_) {
        return OPUS_INVALID_STATE;
    }

    return opus_encode_float(encoder_, input, framesPerBuffer, output, maxOutputBytes);
}

// Return decoded frames per channel. Multiply by channels to count floats.
int AudioCodec::decode(const unsigned char *input, int inputBytes, float *output, int frameSize) const {
    if (!decoder_) {
        return OPUS_INVALID_STATE;
    }

    return opus_decode_float(decoder_, input, inputBytes, output, frameSize, 0);
}

// Legacy experiment that returns only the first copied sample. Live audio uses fixed blocks.
float AudioCodec::bufferTrim(const float* bigBuffer, int framesPerBuffer, size_t bufferSize, int channels, long trimStart, int trimLengthMs) {

    // Convert duration to frames first, then count the interleaved samples to allocate.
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
