//
// Created by HuyN on 12/20/2026.
//

#ifndef STACK_RTC_AUDIO_QUEUE_H
#define STACK_RTC_AUDIO_QUEUE_H

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <span>

// Each ring has one producer and one consumer. All counts are interleaved float samples.
class AudioQueue {
public:
    bool tryPush(std::span<const float> input);

    // Consumer-side snapshot of the number of queued interleaved samples
    [[nodiscard]] std::size_t availableSamples() const;
    std::size_t popInto(std::span<float> output);
    [[nodiscard]] bool tryPopExact(std::span<float> output);

private:
    static constexpr std::size_t capacity = 8192;
    static_assert(std::atomic<std::size_t>::is_always_lock_free);

    std::array<float, capacity> samples_{};
    std::atomic<std::size_t> read_{0};
    std::atomic<std::size_t> write_{0};
};

#endif //STACK_RTC_AUDIO_QUEUE_H
