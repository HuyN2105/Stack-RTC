//
// Created by HuyN on 12/20/2026.
//
#include <audio/audio_queue.h>

// Publish the whole block at once. Reject it if the ring has too little free space.
bool AudioQueue::tryPush(std::span<const float> input) {
    const auto write = write_.load(std::memory_order_relaxed);
    const auto read = read_.load(std::memory_order_acquire);
    if (input.size() > capacity - (write - read)) {
        return false;
    }

    for (std::size_t i = 0; i < input.size(); i++) {
        samples_[(write + i) % capacity] = input[i];
    }

    // Release makes the copied samples visible to the consumer before it reads them.
    write_.store(write + input.size(), std::memory_order_release);
    return true;
}

// The counters advance continuously. Only array indexing wraps at capacity.
std::size_t AudioQueue::availableSamples() const {
    const auto read = read_.load(std::memory_order_relaxed);
    const auto write = write_.load(std::memory_order_acquire);
    return write - read;
}

// Playback must fill every output sample, so pad a short read with silence.
std::size_t AudioQueue::popInto(std::span<float> output) {
    const auto read = read_.load(std::memory_order_relaxed);
    const auto write = write_.load(std::memory_order_acquire);
    const auto count = std::min(output.size(), write - read);

    for (std::size_t i = 0; i < count; i++) {
        output[i] = samples_[(read + i) % capacity];
    }

    std::fill(output.begin() + static_cast<long long>(count), output.end(), 0.0f);
    // Publish only the slots we consumed so the producer can safely reuse them.
    read_.store(read + count, std::memory_order_release);
    return count;
}

// Leave partial microphone data queued until a complete Opus block is available.
bool AudioQueue::tryPopExact(std::span<float> output) {
    if (availableSamples() < output.size()) {
        return false;
    }

    popInto(output);
    return true;
}
