//
// Created by HuyN on 12/24/2026.
//

#ifndef STACK_RTC_AUDIO_MIXER_H
#define STACK_RTC_AUDIO_MIXER_H
#include <vector>

#include "audio/audio_codec.h"
#include "audio/audio_device.h"

// One Opus interval holds 960 stereo frames, or 1,920 interleaved floats.
using PcmBlock = std::array<float, AudioCodec::framesPerPacket * AudioDevice::channels>;

// The caller owns the PCM and must keep it alive until mixVoiceBlocks returns.
struct SpeakerBlock {
    const PcmBlock& pcm;
    float gain = 1.0f;
};

PcmBlock mixVoiceBlocks(std::span<const SpeakerBlock> speakers);

#endif //STACK_RTC_AUDIO_MIXER_H
