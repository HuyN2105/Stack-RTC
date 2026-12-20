//
// Created by HuyN on 12/20/2026.
//
#include <audio/audio_queue.h>

bool AudioQueue::tryPush(std::span<const float> input) {
    const auto write = write_.load(std::memory_order_relaxed);
    const auto read = read_.load(std::memory_order_acquire);
    if (input.size() > capacity - (write - read)) {
        return false;
    }

    for (std::size_t i = 0; i < input.size(); i++) {
        samples_[(write + i) % capacity] = input[i];
    }

    write_.store(write + input.size(), std::memory_order_release);
    return true;
}

void AudioQueue::popInto(std::span<float> output) {
    const auto read = read_.load(std::memory_order_relaxed);
    const auto write = write_.load(std::memory_order_acquire);
    const auto count = static_cast<long long>(std::min(output.size(), write - read));

    for (std::size_t i = 0; i < count; i++) {
        output[i] = samples_[(read + i) % capacity];
    }

    std::fill(output.begin() + count, output.end(), 0.0f);
    read_.store(read + count, std::memory_order_release);
}

bool AudioQueue::tryPopExact(std::span<float> output) {
    const auto read = read_.load(std::memory_order_relaxed);
    const auto write = write_.load(std::memory_order_acquire);

    if (write - read < output.size()) {
        return false;
    }

    popInto(output);
    return true;
}
