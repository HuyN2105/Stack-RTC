//
// Created by HuyN on 12/24/2026.
//
#include <algorithm>
#include <array>
#include <cmath>

#include "audio/audio_mixer.h"
#include "test_check.h"

namespace {
bool near(float actual, float expected) {
    return std::abs(actual - expected) < 1e-6f;
}

void testGainAndStereo() {
    PcmBlock voice{};
    voice[0] = 0.6f;
    voice[1] = -0.2f;
    const std::array solo{SpeakerBlock{voice}};
    check(mixVoiceBlocks(solo) == voice, "One voice at unity gain should pass through");

    const std::array speakers{SpeakerBlock{voice, 0.5f}, SpeakerBlock{voice, 0.0f}};
    const auto mixed = mixVoiceBlocks(speakers);
    check(near(mixed[0], 0.3f) && near(mixed[1], -0.1f),
          "Apply gain independently to left and right and ignore the muted voice");
    check(std::all_of(mixed.begin() + 2, mixed.end(), [](float sample) { return sample == 0.0f; }),
          "Silent frames should stay silent");
}

void testOverlap() {
    PcmBlock p1{}, p2{};
    p1.fill(0.3f);
    // At 48 kHz, 6 ms is 288 frames or 576 interleaved stereo samples.
    constexpr std::size_t start = 6 * AudioDevice::sampleRate / 1000 * AudioDevice::channels;
    std::fill(p2.begin() + start, p2.end(), 0.2f);
    const std::array speakers{SpeakerBlock{p1}, SpeakerBlock{p2}};
    const auto mixed = mixVoiceBlocks(speakers);
    for (std::size_t i = 0; i < mixed.size(); ++i) {
        check(near(mixed[i], i < start ? 0.3f : 0.5f), "P2 should join P1 exactly at 6 ms");
    }
}

void testPeakScaling() {
    PcmBlock voice{};
    voice.fill(0.4f);
    voice[0] = 0.2f;
    voice[1] = -0.4f;
    const std::array speakers{SpeakerBlock{voice}, SpeakerBlock{voice},
                              SpeakerBlock{voice}, SpeakerBlock{voice}};
    const auto mixed = mixVoiceBlocks(speakers);
    check(near(mixed[0], 0.475f) && near(mixed[1], -0.95f),
          "Scale both channels equally and preserve the negative peak");
    for (std::size_t i = 2; i < mixed.size(); ++i) {
        check(near(mixed[i], 0.95f), "Four overlapping voices should peak at 0.95");
    }
}
}

int main() {
    check(mixVoiceBlocks({}) == PcmBlock{}, "No speakers should produce silence");
    testGainAndStereo();
    testOverlap();
    testPeakScaling();
}
