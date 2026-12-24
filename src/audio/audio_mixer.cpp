//
// Created by HuyN on 12/24/2026.
//

#include "audio/audio_mixer.h"

#include <cmath>

// Sum matching interleaved samples so every speaker occupies the same 20 ms.
PcmBlock mixVoiceBlocks(std::span<const SpeakerBlock> speakers) {
    PcmBlock mixed{};

    for (const auto&[pcm, gain] : speakers) {
        for (int i = 0; i < pcm.size(); i++) {
            mixed[i] += pcm[i] * gain;
        }
    }

    // Use the loudest absolute sample across both channels to choose one gain for the block.
    constexpr float celling = 0.95f;
    float peak = 0.0f;
    for (const auto& i : mixed) {
        peak = std::max(peak, std::fabs(i));
    }
    // Reduce peaks above the ceiling while preserving the stereo balance.
    const float gain = peak > celling ? celling / peak : 1.0f;

    for (auto& i : mixed) {
        i *= gain;
    }

    return mixed;
}
