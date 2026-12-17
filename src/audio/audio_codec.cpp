//
// Created by HuyN on 12/17/2026.
//

#include "audio/audio_codec.h"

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
