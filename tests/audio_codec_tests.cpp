#include <array>
#include <cmath>
#include <numbers>

#include "audio/audio_codec.h"
#include "test_check.h"

int main() {
    constexpr int sampleRate = 48000;
    constexpr int channels = 2;
    constexpr int frames = AudioCodec::framesPerPacket;
    std::array<float, frames * channels> input{}, output{};
    std::array<unsigned char, 1194> packet{};
    AudioCodec sender, listener;

    check(sender.encode(input.data(), frames, packet.data(), packet.size()) == OPUS_INVALID_STATE,
          "Encoding before initialization should fail");
    check(listener.decode(packet.data(), 1, output.data(), frames) == OPUS_INVALID_STATE,
          "Decoding before initialization should fail");
    check(sender.createEncoder(sampleRate, channels) == OPUS_OK, "Initialize stereo encoder");
    check(listener.createDecoder(sampleRate, channels) == OPUS_OK, "Initialize stereo decoder");

    float peak = 0.0f;
    for (int block = 0; block < 4; ++block) {
        for (int frame = 0; frame < frames; ++frame) {
            const auto time = static_cast<float>(block * frames + frame) / sampleRate;
            const auto sample = 0.25f * std::sin(2 * std::numbers::pi_v<float> * 440 * time);
            input[frame * channels] = sample;
            input[frame * channels + 1] = sample;
        }
        const auto bytes = sender.encode(input.data(), frames, packet.data(), packet.size());
        check(bytes > 0 && bytes <= static_cast<int>(packet.size()), "Opus should produce a packet");
        check(listener.decode(packet.data(), bytes, output.data(), frames) == frames,
              "Opus should decode one 20 ms block");
        for (const auto sample : output) {
            check(std::isfinite(sample), "Decoded PCM should contain only finite samples");
            peak = std::max(peak, std::abs(sample));
        }
    }
    check(peak > 0.02f, "The decoded tone should be audible after encoder startup");
}
